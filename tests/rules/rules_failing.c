/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_model.h"

/*
** Two modules share their types, and each change of the world can come while
** another waits: from a system, an observer, init, reload and shutdown. Each
** of them can fail, stop its module or trap. The host spawns, writes, loads,
** reloads and unloads between 2 phases. After each call of the host the world
** is sound: a new world of the same modules takes its image, and is the same.
*/
constexpr uint32_t FAILING_STEPS = 16;
constexpr uint32_t FAILING_TYPES = 5;
constexpr uint32_t FAILING_EDITS = 6;
constexpr uint32_t FAILING_IDS = 24;

static const char *const IDENTITIES[2] = { "pa:one@0.1.0", "pb:two@0.1.0" };
static const char *const TYPES[FAILING_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3", "pa:T4" };
static const char *const FILES[2][2] = { { "planned", "planned-two" },
    { "planned-three", "planned-four" } };

enum failing_step : uint32_t { DID_RUN, DID_SPAWN, DID_WRITE, DID_LOAD,
    DID_RELOAD, DID_UNLOAD, DID_ALL };

/*
** A module of the world: what it states, and if the world has it. It is
** broken after a reload that failed when its old instance was gone.
*/
typedef struct {
    plan_t states;
    bool on;
    bool broken;
    bool guarded;
    uint32_t since;
    int64_t failures;
} failing_one_t;

typedef struct {
    model_t m;
    plan_world_t w;
    failing_one_t one[2];
    uint32_t did[DID_ALL];
    uint32_t failed[DID_ALL];
} failing_t;

static void open_config(plan_world_t *w)
{
    static const bridge_order_t ORDER[8] = {
        { "pa:one:oa", "pb:two:oa" }, { "pa:one:oa", "pb:two:ob" },
        { "pa:one:ob", "pb:two:oa" }, { "pa:one:ob", "pb:two:ob" },
        { "pa:one:ca", "pb:two:ca" }, { "pa:one:ca", "pb:two:cb" },
        { "pa:one:cb", "pb:two:ca" }, { "pa:one:cb", "pb:two:cb" } };

    *w = (plan_world_t){ .wide = true, .roomy = true, .order = ORDER,
        .order_count = 8 };
}

static int load(plan_world_t *w, const failing_one_t *x, uint32_t which,
    const plan_t *plan, uint32_t peer, bool again)
{
    const plan_module_t m = { .identity = IDENTITIES[which],
        .file = FILES[peer][which], .grants = TYPES,
        .grant_count = which ? FAILING_TYPES : 0,
        .failures = peer ? 1 : x->failures,
        .reload = again, .guarded = x->guarded };

    return (plan_load(w, plan, &m));
}

/* Loads module i as the world has it. */
static bool copy_module(const failing_t *s, plan_world_t *peer, uint32_t i,
    rules_try_t *t)
{
    const failing_one_t *x = &s->one[i];
    plan_t p = x->states;

    if (!x->on)
        return (true);
    if (load(peer, x, i, &p, 1, false))
        return (kept_fail(t, "no peer module: %s", plan_heard.error));
    plan_add(&p, "r 2 %u 1", 6);
    return (!x->broken || load(peer, x, i, &p, 1, true)
        || kept_fail(t, "the peer reloads what must fail"));
}

/* A module that does nothing loads, whatever the world went through. */
static bool try_idle(failing_t *s, rules_try_t *t)
{
    failing_one_t *x;

    for (uint32_t i = 0; i < 2; i++) {
        x = &s->one[i];
        if (x->on || x->since != s->did[DID_LOAD])
            continue;
        x->on = !load(&s->w, x, i, &x->states, 0, false);
        if (!x->on && !strstr(plan_heard.error, "do not fit"))
            return (kept_fail(t, "an idle module: %s", plan_heard.error));
    }
    return (true);
}

/*
** A new world of the same modules takes the image, and gives the same. Its
** modules stop at 1 failure, so the image can state more failures than they
** may have. It then runs, and says why it stops one.
*/
static bool judge(failing_t *s, rules_try_t *t)
{
    plan_world_t peer;
    uint64_t sums[2] = {};
    char error[PLAN_LINE];
    bool ok;

    snprintf(error, sizeof(error), "%s", plan_heard.error);
    open_config(&peer);
    ok = !plan_open(&peer) || kept_fail(t, "no peer: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = copy_module(s, &peer, i ^ (s->one[0].since > s->one[1].since), t);
    ok = ok && kept_carry(&s->w, &peer, -1, t);
    if (ok && (bridge_checksum(s->w.h.w, &sums[0])
        || bridge_checksum(peer.h.w, &sums[1]) || sums[0] != sums[1]))
        ok = kept_fail(t, "the checksums differ: %s", plan_heard.error);
    if (ok)
        (void)bridge_run_phase(peer.h.w, "update");
    plan_close(&peer);
    return (ok);
}

/* Keeps the ids that the modules say they made, the newest ones at last. */
static void hear_ids(failing_t *s)
{
    const plan_record_t *k = plan_heard.r;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (strcmp(k[i].text, "made") || !k[i].arg[1])
            continue;
        if (s->m.count == PLAYED_MADE) {
            memmove(&s->m.made[1], &s->m.made[2],
                (PLAYED_MADE - 2) * sizeof(*s->m.made));
            s->m.count--;
        }
        s->m.made[s->m.count++] = (uint64_t)k[i].arg[0] << 32
            | k[i].arg[1];
    }
}

/* Draws the calls of an actor at a run of it. */
static void add_calls(failing_t *s, rules_rng_t *r, plan_t *p, uint32_t actor,
    uint32_t run)
{
    const uint32_t count = rules_below(r, 9);
    char line[PLAN_LINE];
    uint32_t w[PLAYED_WORDS];
    int at = snprintf(line, sizeof(line), "c %u %u ", actor, run);

    for (uint32_t i = 0; i < count; i++) {
        while (!model_draw_call(&s->m, r, w))
            continue;
        for (uint32_t n = 0; n < PLAYED_WORDS; n++)
            at += snprintf(line + at, sizeof(line) - (size_t)at, "%s%u",
                i || n ? "," : "", w[n]);
    }
    if (count)
        plan_add(p, "%s", line);
}

/*
** The shutdown of an old instance names the ids just before its own last one:
** beside a new instance, these are of the copies that wait in its queue.
*/
static void add_reach(failing_t *s, rules_rng_t *r, plan_t *p)
{
    char line[PLAN_LINE] = "c 7 1 0,0,0,0";
    uint32_t w[PLAYED_WORDS];
    int at = (int)strlen(line);

    for (uint32_t i = 0; i < 8; i++) {
        while (!model_draw_call(&s->m, r, w) || !w[1]
            || w[0] < PLAYED_DESTROY || w[0] == PLAYED_CLONE)
            continue;
        at += snprintf(line + at, sizeof(line) - (size_t)at, ",%u,%u,%u,%u",
            w[0], PLAYED_BACK + rules_below(r, 6), w[2], w[3]);
    }
    plan_add(p, "%s", line);
}

/* 1 of 3 actors has a run that fails: 1 answers 3, 5 traps, 6 answers -5. */
static void add_failure(rules_rng_t *r, plan_t *p, uint32_t actor)
{
    static const uint32_t HOW[4] = { 1, 5, 6, 4 };
    const uint32_t how = HOW[rules_below(r, 4)];

    if (!rules_below(r, 3))
        plan_add(p, "r 2 %u %u,%u,%u", actor, actor >= 6 ? how
            : rules_below(r, 2) * how, rules_below(r, 2) * how, how);
}

/* The entities that a new instance knows from the start. */
static void add_ids(const failing_t *s, plan_t *p)
{
    char line[PLAN_LINE] = "i ";
    int at = 2;
    const uint32_t from = s->m.count > FAILING_IDS ? s->m.count - FAILING_IDS
        : 1;

    for (uint32_t i = from; i < s->m.count; i++)
        at += snprintf(line + at, sizeof(line) - (size_t)at, "%s%u.%u",
            i > from ? "," : "", (uint32_t)(s->m.made[i] >> 32),
            (uint32_t)s->m.made[i]);
    if (at > 2)
        plan_add(p, "%s", line);
}

/* What the 2 modules state is the same but for what they do. */
static plan_t draw_plan(failing_t *s, rules_rng_t *r, uint32_t which)
{
    plan_t p = s->one[which].states;

    s->m.planned = s->m.count > FAILING_IDS ? FAILING_IDS + 1 : s->m.count;
    add_ids(s, &p);
    for (uint32_t i = 0; i < 2; i++) {
        if (i && rules_below(r, 2))
            add_reach(s, r, &p);
        else
            add_calls(s, r, &p, 6 + i, 1);
        for (uint32_t run = 1; run < 3; run++)
            add_calls(s, r, &p, i, run);
        for (uint32_t run = 1; i < s->m.watcher_count && run < 4; run++)
            add_calls(s, r, &p, 2 + i, run);
        add_failure(r, &p, i);
        add_failure(r, &p, 2 + i);
        if (!rules_below(r, 3))
            add_failure(r, &p, 6 + i);
    }
    return (p);
}

/* An observer states each type that its calls can change. */
static void add_line(plan_t *p, const model_t *m, const char *line)
{
    const char *at = line[0] == 'o' ? strstr(line, " - - ") : nullptr;

    if (!at)
        plan_add(p, "%s", line);
    else
        plan_add(p, "%.*s %s %.*s %s", (int)(at - line), line,
            p->count > m->type_count + 1 ? "0" : "-",
            (int)(2 * m->type_count - 1), "0,1,2,3,4", at + 5);
}

static bool open_world(failing_t *s, rules_rng_t *r, rules_try_t *t)
{
    model_t *m = &s->m;

    memset(s, 0, sizeof(*s));
    m->count = 1;
    do {
        m->plan.count = 0;
        model_draw_types(m, r);
    } while (m->type_count > FAILING_TYPES);
    do {
        m->plan.count = m->type_count;
        model_draw_watchers(m, r);
    } while (m->watcher_count > 2);
    for (uint32_t i = 0; i < 2; i++) {
        plan_add(&m->plan, "a %u %.*s", 1 + rules_below(r, 2),
            (int)(2 * m->type_count - 1), "0,1,2,3,4");
        s->one[i].guarded = rules_below(r, 2);
        s->one[i].failures = rules_below(r, 2) ? BRIDGE_NO_LIMIT : 2;
    }
    for (uint32_t i = 0; i < 2; i++) {
        plan_add(&s->one[i].states, "p %u", 1 + rules_below(r, 3));
        for (uint32_t n = 0; n < m->plan.count; n++)
            add_line(&s->one[i].states, m, m->plan.lines[n]);
    }
    open_config(&s->w);
    return (!plan_open(&s->w) || kept_fail(t, "no world: %s",
        plan_heard.error));
}

/* The host attaches, detaches and destroys, as a module. */
static int write_some(failing_t *s, rules_rng_t *r, uint32_t which)
{
    static alignas(8) uint8_t values[FAILING_EDITS][PLAYED_SIZE
        + PLAYED_ITEMS];
    bridge_edit_t edits[FAILING_EDITS];
    uint32_t w[PLAYED_WORDS];
    uint32_t count = 0;

    while (count < FAILING_EDITS && s->m.count > 1) {
        w[1] = 1 + rules_below(r, s->m.count - 1);
        w[2] = rules_below(r, s->m.type_count);
        w[3] = rules_below(r, 4) * rules_below(r, 1000);
        if (s->m.types[w[2]].storage == BRIDGE_MESSAGE)
            w[2] = 0;
        if (s->m.types[w[2]].storage == BRIDGE_SINGLETON)
            w[1] = 0;
        model_put_value(&s->m, w, values[count]);
        edits[count] = (bridge_edit_t){ (enum bridge_edit_kind)(1
            + rules_below(r, w[1] ? 3 : 2)), s->m.types[w[2]].type,
            s->m.made[w[1]], s->m.types[w[2]].l->size ? values[count]
            : nullptr };
        count++;
    }
    return (bridge_write(s->w.h.w, IDENTITIES[which], edits, count));
}

static void find_types(failing_t *s)
{
    for (uint32_t k = 0; k < s->m.type_count; k++)
        s->m.types[k].type = plan_find_type(s->w.h.w, TYPES[k]);
}

/* Makes 1 call of the host. Gives which, and tells if it was refused. */
static enum failing_step step(failing_t *s, rules_rng_t *r, int *got)
{
    const uint32_t which = rules_below(r, 2);
    failing_one_t *x = &s->one[which];
    uint32_t what = rules_below(r, 12);
    uint64_t ids[PLAN_SPAWNS];
    plan_t p;

    if (!x->on || what < 2) {
        p = draw_plan(s, r, which);
        *got = load(&s->w, x, which, &p, 0, x->on);
        what = x->on ? DID_RELOAD : DID_LOAD;
        x->broken = *got && plan_said("is stopped: its reload");
        x->since = x->on ? x->since : s->did[DID_LOAD] + 1;
        x->on = x->on || !*got;
        find_types(s);
        return (what);
    }
    if (what == 2) {
        *got = bridge_unload(s->w.h.w, IDENTITIES[which]);
        x->on = *got != 0;
        find_types(s);
        return (DID_UNLOAD);
    }
    if (what < 5) {
        *got = bridge_spawn(s->w.h.w, IDENTITIES[which], ids,
            PLAN_SPAWNS - rules_below(r, 2) * rules_below(r, PLAN_SPAWNS));
        return (DID_SPAWN);
    }
    if (what < 7) {
        *got = write_some(s, r, which);
        return (DID_WRITE);
    }
    *got = bridge_run_phase(s->w.h.w, "update");
    return (DID_RUN);
}

/*
** A system fails until its module stops, and the world takes back its image of
** before. The module runs again, and no barrier stops it for the old failures.
*/
static bool take_back(rules_rng_t *r, rules_try_t *t)
{
    static const char *const FAILS[3] = { "r 0 0 1,0", "r 0 0 1,1,0",
        "r 0 0 1,1,1,0" };
    const uint32_t most = 1 + rules_below(r, 3);
    const plan_module_t m = { .identity = IDENTITIES[0], .file = FILES[0][0],
        .failures = most };
    plan_world_t w = { .gap = BRIDGE_NONE };
    rules_bytes_t b = {};
    plan_t p = {};
    bool ok;

    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "s update - - -");
    plan_add(&p, "%s", FAILS[most - 1]);
    ok = !plan_open(&w) && !plan_load(&w, &p, &m);
    if (ok)
        b = rules_take(w.h.w, -1);
    for (uint32_t i = 0; ok && i < most; i++)
        ok = !bridge_run_phase(w.h.w, "update");
    ok = ok && plan_said("' reached its max_system_failures")
        && !bridge_apply_image(w.h.w, b.at, (uint64_t)b.len);
    plan_forget();
    ok = ok && !bridge_run_phase(w.h.w, "update")
        && plan_count_said("ran", IDENTITIES[0]) == 1
        && !plan_said("is stopped");
    plan_close(&w);
    free(b.at);
    return (ok || kept_fail(t, "a module that stopped at %u failures does "
        "not run on after an image of before: %s", most, plan_heard.error));
}

/* Loads a module whose observer queues a change and then stops it. */
static bool load_leaver(plan_world_t *w, uint32_t peer)
{
    const plan_module_t m = { .identity = IDENTITIES[0],
        .file = FILES[peer][0], .failures = 1 };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "o %u 0.1.1 - 0 -", (uint32_t)BRIDGE_ON_ATTACH);
    plan_add(&p, "c 6 1 %u,0,0,0,%u,1,0,7", PLAYED_SPAWN, PLAYED_ATTACH);
    plan_add(&p, "c 2 1 %u,1,0,0", PLAYED_DETACH);
    plan_add(&p, "r 2 2 1");
    *w = (plan_world_t){};
    return (!plan_open(w) && !plan_load(w, &p, &m));
}

/*
** A module stops while a change waits. A new world takes the image, and the
** shutdown there finds the room of changes that is left.
*/
static bool leave_queue(rules_try_t *t)
{
    plan_world_t w[2];
    rules_bytes_t b = {};
    const bool opens[2] = { load_leaver(&w[0], 0), load_leaver(&w[1], 1) };
    bool ok = opens[0] && opens[1]
        && plan_is_stopped(w[0].h.w, IDENTITIES[0]);

    ok = ok && !bridge_run_phase(w[1].h.w, "update");
    if (ok)
        b = rules_take(w[0].h.w, -1);
    ok = ok && !bridge_apply_image(w[1].h.w, b.at, (uint64_t)b.len);
    free(b.at);
    plan_close(&w[0]);
    plan_close(&w[1]);
    return (ok || kept_fail(t, "a module does not stop with its queue: %s",
        plan_heard.error));
}

bool rules_failing(rules_try_t *t)
{
    static failing_t s;
    static uint64_t messages;
    static const char *const NAMES[DID_ALL] = { "phases", "spawns", "writes",
        "loads", "reloads", "unloads" };
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 83 };
    enum failing_step last = DID_ALL;
    const uint64_t before = kept_count_messages();
    bool ok = open_world(&s, &r, t);
    int got = 0;

    /* A call can write a reference to an entity that went before. */
    inputs_name_dead();
    for (uint32_t i = 0; ok && i < FAILING_STEPS; i++) {
        plan_forget();
        last = step(&s, &r, &got);
        hear_ids(&s);
        s.did[last]++;
        s.failed[last] += got != 0;
        ok = judge(&s, t) && (last != DID_LOAD || !got
            || (try_idle(&s, t) && judge(&s, t)));
        if (!ok)
            printf("failing: seed %llu, step %u of the %s gave %d\n",
                (unsigned long long)t->seed, i, NAMES[last], got);
    }
    plan_close(&s.w);
    ok = ok && take_back(&r, t) && leave_queue(t);
    messages += kept_count_messages() - before;
    rules_need("messages in an image that a peer takes", messages);
    for (uint32_t i = 0; i < DID_ALL; i++)
        printf("failing: seed %llu: %u %s, %u refused\n",
            (unsigned long long)t->seed, s.did[i], NAMES[i], s.failed[i]);
    return (ok);
}
