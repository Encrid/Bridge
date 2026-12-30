/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** Three modules with systems of each kind of enum bridge_run run on 1 to 4
** threads. The trace gives a number, a name and a thread to each begin and
** each end, and the rule judges when and where each call ran. A twin with 1
** thread gives the same lines, calls and checksum. With validate on, no 2 calls
** overlap: docs/extern/bridge.h.md, *validate*.
*/
constexpr uint32_t TURNS_MODULES = 3;
constexpr uint32_t TURNS_OWN = 4;
constexpr uint32_t TURNS_NAMES = TURNS_MODULES * TURNS_OWN;
constexpr uint32_t TURNS_STEPS = 512;
constexpr uint32_t TURNS_BARRIER = TURNS_NAMES;
constexpr uint32_t TURNS_FRAMES = 3;

typedef struct {
    uint32_t name;
    uint32_t thread;
    bool begin;
} turns_step_t;

typedef struct {
    enum bridge_run run;
    uint32_t phase;
} turns_system_t;

typedef struct {
    turns_system_t s[TURNS_OWN];
    uint32_t count;
    uint8_t split;
    bool pinned;
} turns_module_t;

/* A pair of names that must begin before 1 of them ends. */
typedef struct {
    turns_module_t m[TURNS_MODULES];
    uint32_t threads;
    uint32_t met[2];
    bool meet;
    bool validates;
} turns_plan_t;

static const char *const ID[TURNS_MODULES] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0" };

static turns_step_t steps[TURNS_STEPS];
static _Atomic uint32_t step_count;
static _Atomic uint32_t begun[TURNS_NAMES + 1];
static const turns_plan_t *plan;

static uint32_t name_of(const bridge_trace_t *t)
{
    for (uint32_t i = 0; i < TURNS_MODULES && !t->barrier; i++)
        if (t->name[1] == ID[i][1])
            return (i * TURNS_OWN + (uint32_t)(t->name[t->name_len - 1]
                - 'a'));
    return (TURNS_BARRIER);
}

/*
** A begin takes some time, so that a call that comes too early shows. The 2
** systems that must run at the same time wait for each other in it. A begin is
** in the list before the other thread can see it, so no end comes before it.
*/
static void hear_step([[maybe_unused]] void *ud, const bridge_trace_t *t)
{
    const uint32_t name = name_of(t);
    const bool begin = t->step == BRIDGE_TRACE_BEGIN;
    uint32_t other = UINT32_MAX;
    uint32_t at = 0;

    at = atomic_fetch_add(&step_count, 1);
    if (at < TURNS_STEPS)
        steps[at] = (turns_step_t){ name, host_get_thread_id(), begin };
    if (begin)
        begun[name]++;
    if (!begin || name == TURNS_BARRIER)
        return;
    if (plan->meet && (name == plan->met[0] || name == plan->met[1]))
        other = plan->met[name == plan->met[0]];
    if (other != UINT32_MAX)
        (void)rules_turns_wait(&begun[other], 1);
    for (volatile uint32_t i = 0; i < 2000; i++)
        continue;
}

static void set_threads(host_t *h, void *ud)
{
    h->cfg.threads = *(const uint32_t *)ud;
    h->cfg.phases = h->phases;
    if (plan->validates)
        h->cfg.validate = BRIDGE_TRUE;
}

/* The last system of the module before k in its phase, or "-". */
static const char *find_before(const turns_module_t *m, uint32_t k)
{
    static char text[4];
    uint32_t at = k;

    while (at && m->s[at - 1].phase != m->s[k].phase)
        at--;
    snprintf(text, sizeof(text), "%u", at - (at != 0));
    return (at ? text : "-");
}

/* The next system in the one order of all names, for the pairs. */
static uint32_t put_pairs(const turns_plan_t *p, bridge_order_t *pairs,
    char (*names)[16])
{
    uint32_t last[2] = { UINT32_MAX, UINT32_MAX };
    uint32_t n = 0;

    for (uint32_t i = 0; i < TURNS_NAMES; i++) {
        const turns_module_t *m = &p->m[i % TURNS_MODULES];
        const uint32_t k = i / TURNS_MODULES;
        const uint32_t name = i % TURNS_MODULES * TURNS_OWN + k;
        uint32_t phase;

        snprintf(names[name], 16, "%.*s:s%c",
            (int)(strchr(ID[i % TURNS_MODULES], '@') - ID[i
                % TURNS_MODULES]), ID[i % TURNS_MODULES], (char)('a' + k));
        if (k >= m->count)
            continue;
        phase = m->s[k].phase;
        if (last[phase] != UINT32_MAX)
            pairs[n++] = (bridge_order_t){ names[last[phase]],
                names[name] };
        last[phase] = name;
    }
    return (n);
}

/*
** In 1 of 2 seeds a system runs alone, and then pairs give all systems 1
** order. Else the first systems of the modules share a level.
*/
static bool draw(turns_plan_t *p, uint64_t seed, rules_rng_t *r)
{
    const bool alone = seed / 4 % 2 != 0;
    uint32_t free[TURNS_MODULES];
    uint32_t n = 0;

    *p = (turns_plan_t){ .threads = 1 + rules_turn(seed) % 4 };
    for (uint32_t i = 0; i < TURNS_MODULES; i++) {
        turns_module_t *m = &p->m[i];

        m->count = 1 + rules_below(r, TURNS_OWN);
        m->split = (uint8_t)(1 + rules_below(r, 4));
        m->pinned = rules_below(r, 5) == 0;
        for (uint32_t k = 0; k < m->count; k++) {
            m->s[k].phase = k ? rules_below(r, 2) : 0;
            m->s[k].run = (enum bridge_run)(BRIDGE_RUN_SHARED
                + rules_below(r, 4));
            if (m->s[k].run == BRIDGE_RUN_EXCLUSIVE && !alone)
                m->s[k].run = BRIDGE_RUN_SHARED;
        }
        if (!m->pinned && m->s[0].run == BRIDGE_RUN_SHARED)
            free[n++] = i;
        for (uint32_t k = 0; k < m->count; k++)
            if (m->s[k].run == BRIDGE_RUN_PINNED && n && free[n - 1] == i)
                n--;
    }
    p->validates = rules_below(r, 3) == 0;
    p->meet = !alone && n > 1 && p->threads > 1 && !p->validates;
    for (uint32_t i = 0; p->meet && i < 2; i++)
        p->met[i] = free[i] * TURNS_OWN;
    return (alone);
}

/* With the flag shared, each system is told as shared, against the model. */
static bool open_world(plan_world_t *w, turns_plan_t *p, bool alone,
    uint32_t *threads, rules_try_t *t)
{
    static const char *const FILES[TURNS_MODULES] = { "planned",
        "planned-two", "planned-three" };
    static const char *const PHASES[2] = { "update", "present" };
    static char names[TURNS_NAMES][16];
    static bridge_order_t pairs[TURNS_NAMES];
    const bool shared = t->flag && !strcmp(t->flag, "shared");
    bool ok;

    *w = (plan_world_t){ .set = set_threads, .ud = threads,
        .profile = true, .order = pairs };
    w->order_count = alone ? put_pairs(p, pairs, names) : 0;
    if (!w->order_count)
        w->order = nullptr;
    ok = !plan_open(w);
    for (uint32_t i = 0; ok && i < TURNS_MODULES; i++) {
        const turns_module_t *m = &p->m[i];
        const plan_module_t s = { .identity = ID[i], .file = FILES[i],
            .split = m->split, .pinned = m->pinned };
        plan_t lines = {};

        plan_add(&lines, "t 1 1 4 4 %.2s:T { uint32_t v; }", ID[i]);
        for (uint32_t k = 0; k < m->count; k++)
            plan_add(&lines, "k %s %u 0.1.1 %s -", PHASES[m->s[k].phase],
                (uint32_t)(shared ? BRIDGE_RUN_SHARED : m->s[k].run),
                alone ? find_before(m, k) : "-");
        ok = !plan_load(w, &lines, &s);
    }
    ok = ok && !bridge_set_trace(w->h.w, hear_step, nullptr);
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

static const turns_system_t *system_of(const turns_plan_t *p, uint32_t name)
{
    return (&p->m[name / TURNS_OWN].s[name % TURNS_OWN]);
}

/* How many calls a system gets in a run of its phase. */
static uint32_t count_slices(const turns_plan_t *p, uint32_t name)
{
    return (system_of(p, name)->run == BRIDGE_RUN_SPLIT
        ? p->m[name / TURNS_OWN].split : 1);
}

/*
** 2 calls of 1 module overlap only if a worker runs 1 of them: a slice of a
** split system.
*/
static bool share_instance(const turns_plan_t *p, uint32_t a, uint32_t b)
{
    return (a / TURNS_OWN == b / TURNS_OWN && count_slices(p, a) == 1
        && count_slices(p, b) == 1);
}

/*
** Where a step is wrong: another thread than that of the host, a call
** beside one that it must not overlap, or an end with no begin.
*/
static const char *judge_step(const turns_plan_t *p, const turns_step_t *s,
    uint32_t host, uint32_t *open)
{
    const uint32_t n = s->name;
    const bool barrier = n == TURNS_BARRIER;
    const bool pinned = barrier || p->m[n / TURNS_OWN].pinned
        || system_of(p, n)->run == BRIDGE_RUN_PINNED || p->threads == 1
        || system_of(p, n)->run == BRIDGE_RUN_EXCLUSIVE;

    if (pinned && s->thread != host)
        return ("a step on a thread that is not the one of the host");
    if (!s->begin)
        return (open[n]-- ? nullptr : "an end with no begin");
    for (uint32_t k = 0; k <= TURNS_BARRIER; k++) {
        if (!open[k] || (k == n && !barrier && !p->validates
            && count_slices(p, n) > 1))
            continue;
        if (p->validates || barrier || k == TURNS_BARRIER || k == n || share_instance(p, n,
            k) || system_of(p, n)->run == BRIDGE_RUN_EXCLUSIVE
            || system_of(p, k)->run == BRIDGE_RUN_EXCLUSIVE)
            return ("a call beside one that it must not overlap");
    }
    open[n]++;
    return (nullptr);
}

static bool judge(const turns_plan_t *p, uint32_t phase, uint32_t host,
    rules_try_t *t)
{
    uint32_t open[TURNS_NAMES + 1] = {};
    uint32_t alone = 0;
    uint32_t want;
    const char *why = step_count > TURNS_STEPS ? "too many steps" : nullptr;
    uint32_t i = 0;

    for (; !why && i < step_count; i++)
        why = judge_step(p, &steps[i], host, open);
    if (why)
        return (kept_fail(t, "step %u of phase %u, name %u: %s", i - 1,
            phase, steps[i ? i - 1 : 0].name, why));
    for (uint32_t n = 0; n < TURNS_NAMES; n++) {
        const bool has = n % TURNS_OWN < p->m[n / TURNS_OWN].count
            && system_of(p, n)->phase == phase;

        want = has ? count_slices(p, n) : 0;
        alone += has && system_of(p, n)->run == BRIDGE_RUN_EXCLUSIVE;
        if (begun[n] != want || open[n])
            return (kept_fail(t, "system %u has %u calls in phase %u, and "
                "the model %u", n, begun[n], phase, want));
    }
    return (begun[TURNS_BARRIER] == 1 + 2 * alone || kept_fail(t, "%u "
        "barriers in phase %u with %u systems that run alone",
        begun[TURNS_BARRIER], phase, alone));
}

/* The threads that ran a step are at most those of the config. */
static bool judge_threads(const turns_plan_t *p, rules_try_t *t)
{
    uint32_t seen[8];
    uint32_t n = 0;
    uint32_t k;

    for (uint32_t i = 0; i < step_count; i++) {
        k = 0;
        while (k < n && seen[k] != steps[i].thread)
            k++;
        if (k == n && n < 8)
            seen[n++] = steps[i].thread;
    }
    return (n <= p->threads || kept_fail(t, "%u threads run %u", p->threads,
        n));
}

static bool judge_met(const turns_plan_t *p, rules_try_t *t)
{
    uint32_t open[2] = {};
    bool met = false;

    for (uint32_t i = 0; i < step_count; i++)
        for (uint32_t k = 0; k < 2; k++)
            if (steps[i].name == p->met[k]) {
                open[k] = steps[i].begin;
                met = met || (open[0] && open[1]);
            }
    return (met || kept_fail(t, "systems %u and %u do not run at the same "
        "time on %u threads", p->met[0], p->met[1], p->threads));
}

/* The lines of the log with their places, and the calls of the profile. */
static uint64_t sum_said(const plan_world_t *w)
{
    bridge_profile_row_t rows[TURNS_NAMES] = {};
    const int n = bridge_profile(w->h.w, rows, TURNS_NAMES);
    uint64_t sum = 1469598103934665603ull;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        const plan_record_t *k = &plan_heard.r[i];

        for (const char *c = k->system; *c; c++)
            sum = (sum ^ (uint8_t)*c) * 1099511628211ull;
        sum = (sum ^ k->place ^ k->barriers << 8) * 1099511628211ull;
        sum = (sum ^ k->arg[0] ^ k->arg[1] << 8) * 1099511628211ull;
    }
    for (int i = 0; i < n; i++)
        sum = (sum ^ rows[i].calls) * 1099511628211ull;
    return (sum);
}

static bool judge_profile(const plan_world_t *w, const turns_plan_t *p,
    rules_try_t *t)
{
    bridge_profile_row_t rows[TURNS_NAMES] = {};
    const int n = bridge_profile(w->h.w, rows, TURNS_NAMES);
    int i = 0;

    for (uint32_t name = 0; name < TURNS_NAMES; name++) {
        if (name % TURNS_OWN >= p->m[name / TURNS_OWN].count)
            continue;
        if (i >= n || rows[i].calls != (uint64_t)TURNS_FRAMES
            * count_slices(p, name))
            return (kept_fail(t, "the profile has %llu calls of system %u",
                i < n ? (unsigned long long)rows[i].calls : 0, name));
        i++;
    }
    return (true);
}

static bool run_world(turns_plan_t *p, bool alone, uint32_t threads,
    uint64_t sums[2], rules_try_t *t)
{
    static const char *const PHASES[2] = { "update", "present" };
    static plan_world_t w;
    const uint32_t host = host_get_thread_id();
    const uint32_t kept = p->threads;
    const bool meet = p->meet;
    bool ok;

    p->threads = threads;
    p->meet = meet && threads > 1;
    plan = p;
    ok = open_world(&w, p, alone, &threads, t);
    plan_forget();
    for (uint32_t i = 0; ok && i < 2 * TURNS_FRAMES; i++) {
        step_count = 0;
        for (uint32_t k = 0; k <= TURNS_BARRIER; k++)
            begun[k] = 0;
        p->meet = meet && threads > 1 && i % 2 == 0;
        ok = !bridge_run_phase(w.h.w, PHASES[i % 2]) || kept_fail(t, "a "
            "phase failed: %s", plan_heard.error);
        ok = ok && judge(p, i % 2, host, t) && judge_threads(p, t)
            && (!p->meet || judge_met(p, t));
    }
    ok = ok && judge_profile(&w, p, t);
    if (ok) {
        sums[0] = sum_said(&w);
        (void)bridge_checksum(w.h.w, &sums[1]);
    }
    plan_close(&w);
    p->threads = kept;
    p->meet = meet;
    return (ok);
}

bool rules_turns(rules_try_t *t)
{
    static turns_plan_t p;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 41 };
    const bool alone = draw(&p, t->seed, &r);
    uint64_t sums[2][2] = {};
    bool ok = run_world(&p, alone, p.threads, sums[0], t)
        && run_world(&p, alone, 1, sums[1], t);

    if (ok && memcmp(sums[0], sums[1], sizeof(sums[0])))
        ok = kept_fail(t, "%u threads give other lines or bytes than 1",
            p.threads);
    ok = ok && rules_turns_held(2 + (uint32_t)(t->seed % 3), t)
        && rules_turns_watch(2 + (uint32_t)(t->seed % 3),
        (uint32_t)(t->seed % 5), t);
    printf("turns: seed %llu: %u threads%s%s\n",
        (unsigned long long)t->seed, p.threads, alone ? ", 1 order" : "",
        p.meet ? ", 2 at the same time" : "");
    return (ok);
}
