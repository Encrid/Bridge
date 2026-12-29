/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** A world has as many systems, or observers, as a word of bits has, 1 fewer or
** 1 more, or 2 words. Pairs of the host tie some of them. A few systems write
** 1 type, and pairs put each of these before the next. They run by level, and
** in a level by the order of the loads: docs/extern/bridge.h.md, *Levels*.
** The model sorts them with no bit.
*/
constexpr uint32_t WORDS_COUNTS[6] = { 63, 64, 65, 127, 128, 129 };
constexpr uint32_t WORDS_MOST = 129;
constexpr uint32_t WORDS_PAIRS = 2 * WORDS_MOST;
constexpr uint32_t WORDS_WRITES = 4;
constexpr uint32_t WORDS_EACH = 5;
constexpr uint32_t WORDS_TYPES = 3 * WORDS_EACH;

static const char HOST[] = "zz:host@0.1.0";
static const char *const TYPES[WORDS_TYPES + 1] = { "m000:T0", "m000:T1",
    "m000:T2", "m000:T3", "m000:T4", "m000:T5", "m000:T6", "m000:T7",
    "m000:T8", "m000:T9", "m000:Ta", "m000:Tb", "m000:Tc", "m000:Td",
    "m000:Te", "m000:C" };

typedef struct {
    plan_world_t w;
    uint32_t count;
    uint32_t own;
    bool hears;
    bool writes[WORDS_MOST];
    uint32_t level[WORDS_MOST];
    uint32_t sorted[WORDS_MOST];
    uint32_t pairs;
    bridge_order_t order[WORDS_PAIRS];
    char name[WORDS_MOST][16];
    uint32_t type[WORDS_MOST];
} words_t;

static void set_words(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.modules = WORDS_MOST + 1;
    h->cfg.budget.systems = WORDS_MOST;
    h->cfg.budget.terms = 2;
}

static void tie(words_t *s, uint32_t from, uint32_t to)
{
    s->order[s->pairs++] = (bridge_order_t){ s->name[from], s->name[to] };
    if (s->level[to] <= s->level[from])
        s->level[to] = s->level[from] + 1;
}

/*
** Each pair goes from an earlier one, so the levels are final in 1 walk. Those
** of 1 word of the jobs hear 5 types of their own. The last one writes the type
** of the writers, so a chain of writers goes into the last word.
*/
static void draw(words_t *s, rules_rng_t *r)
{
    const uint32_t end = s->count - 1;
    uint32_t last = WORDS_MOST;
    uint32_t n = 0;

    for (uint32_t i = 0; i < s->count; i++) {
        (void)snprintf(s->name[i], 16, "m%03u:one:%c%c", i / s->own,
            s->hears ? 'o' : 's', (char)('a' + i % s->own));
        if (i && rules_below(r, 3))
            tie(s, rules_below(r, i), i);
        s->writes[i] = !s->hears && (i == end || (rules_below(r, 6) == 0
            && i / s->own != end / s->own && (last > i || last / s->own
            != i / s->own)));
        if (s->writes[i] && last < i)
            tie(s, last, i);
        last = s->writes[i] ? i : last;
    }
    for (uint32_t level = 0; n < s->count; level++)
        for (uint32_t i = 0; i < s->count; i++)
            if (s->level[i] == level)
                s->sorted[n++] = i;
    for (n = 0; n < s->count; n++)
        s->type[s->sorted[n]] = n / 64 * WORDS_EACH + rules_below(r,
            WORDS_EACH);
}

/* The first module declares the types, and each other one finds them all. */
static void add_types(plan_t *p, bool declares)
{
    for (uint32_t k = 0; k < WORDS_TYPES + 1; k++)
        if (declares)
            plan_add(p, "t 1 1 4 4 %s { uint32_t v; }", TYPES[k]);
        else
            plan_add(p, "f %s 4", TYPES[k]);
}

static bool load(words_t *s, uint32_t first, rules_try_t *t)
{
    static const char *const FILES[4] = { "planned", "planned-two",
        "planned-three", "planned-four" };
    char id[24];
    const plan_module_t m = { .identity = id, .file = FILES[first / s->own
        % 4], .grants = first ? TYPES : nullptr, .grant_count = first
            ? WORDS_TYPES + 1 : 0, .spawns = BRIDGE_NONE };
    plan_t p = {};

    (void)snprintf(id, sizeof(id), "m%03u:one@0.1.0", first / s->own);
    plan_add(&p, "l 6");
    add_types(&p, first == 0);
    for (uint32_t i = first; i < first + s->own && i < s->count; i++) {
        if (s->hears)
            plan_add(&p, "o %u %u.1.1 - - -", (uint32_t)BRIDGE_ON_ENTER,
                s->type[i]);
        else
            plan_add(&p, "s update %u.%u.1 - -", s->writes[i] ? WORDS_TYPES
                : s->type[i], 1 + s->writes[i]);
    }
    return (!plan_load(&s->w, &p, &m) || kept_fail(t, "%s of %u does not "
        "load: %s", id, s->count, plan_heard.error));
}

static bool open_words(words_t *s, rules_try_t *t)
{
    const plan_module_t host = { .identity = HOST, .file = "planned",
        .grants = TYPES, .grant_count = WORDS_TYPES + 1 };
    plan_t p = {};
    bool ok;

    s->w = (plan_world_t){ .set = set_words, .order = s->order,
        .order_count = s->pairs };
    ok = !plan_open(&s->w) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < s->count; i += s->own)
        ok = load(s, i, t);
    plan_add(&p, "l 6");
    add_types(&p, false);
    return (ok && (!plan_load(&s->w, &p, &host) || kept_fail(t, "no host: %s",
        plan_heard.error)));
}

/* The place of the record of a name, or the count of the records. */
static uint32_t find_run(const char *name)
{
    const plan_record_t *k = plan_heard.r;
    uint32_t i = 0;

    while (i < plan_heard.count && (strcmp(k[i].text, "ran") || strncmp(k[i]
        .identity, name, 8) || strcmp(k[i].system + strlen(k[i].system) - 2, name + 9)))
        i++;
    return (i);
}

/*
** Those that are due say so, each 1 time, by level and then by load. A record
** has its place in the run, since a barrier gives the lines by module.
*/
static bool judge(const words_t *s, const bool *due, rules_try_t *t)
{
    int64_t last = -1;
    uint32_t left = 0;

    if (plan_heard.count > PLAN_HEARD)
        return (kept_fail(t, "%u records", plan_heard.count));
    for (uint32_t i = 0; i < plan_heard.count; i++)
        left += !strcmp(plan_heard.r[i].text, "ran");
    for (uint32_t n = 0; n < s->count; n++) {
        const char *name = s->name[s->sorted[n]];
        const uint32_t i = find_run(name);
        const int64_t at = i == plan_heard.count ? -1
            : (int64_t)plan_heard.r[i].place;

        if (!due[s->sorted[n]])
            continue;
        if (at <= last)
            return (kept_fail(t, "%s, number %u of %u, runs at the place %lld, "
                "after the place %lld", name, n, s->count, (long long)at,
                (long long)last));
        last = at;
        left--;
    }
    return (!left || kept_fail(t, "%u of %u run that are not due, or 2 times",
        left, s->count));
}

/*
** The first write triggers only what the first word of the jobs has not. A job
** is 1 system or more, and those of 1 module in 1 level are 1 job.
*/
static bool hear(words_t *s, rules_rng_t *r, rules_try_t *t)
{
    static const uint32_t zero;
    bridge_edit_t e[WORDS_TYPES];
    bool ok = true;

    for (uint32_t i = 0; ok && i < WORDS_WRITES; i++) {
        bool gives[WORDS_TYPES] = {};
        bool due[WORDS_MOST];
        uint32_t count = 0;
        uint64_t id;

        ok = !bridge_spawn(s->w.h.w, HOST, &id, 1);
        for (uint32_t k = i || s->count < 65 ? 0 : WORDS_EACH; k
            < WORDS_TYPES; k++) {
            gives[k] = k + 1 == WORDS_TYPES || rules_below(r, 2);
            if (gives[k])
                e[count++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                    plan_find_type(s->w.h.w, TYPES[k]), id, &zero };
        }
        for (uint32_t n = 0; n < s->count; n++)
            due[n] = gives[s->type[n]];
        plan_forget();
        ok = ok && !bridge_write(s->w.h.w, HOST, e, count);
        ok = (ok || kept_fail(t, "no write: %s", plan_heard.error))
            && judge(s, due, t);
    }
    return (ok);
}

static bool run(words_t *s, rules_try_t *t)
{
    bool due[WORDS_MOST];

    memset(due, true, sizeof(due));
    plan_forget();
    return ((!bridge_run_phase(s->w.h.w, "update") || kept_fail(t, "no "
        "phase: %s", plan_heard.error)) && judge(s, due, t));
}

/* A pair from the last one of a chain to its first one makes a cycle. */
static bool close_cycle(words_t *s, rules_try_t *t)
{
    const uint32_t last = s->sorted[s->count - 1];
    uint32_t first = last;

    for (uint32_t i = s->pairs; i-- > 0;)
        if (s->order[i].after == s->name[first])
            first = (uint32_t)(s->order[i].before - s->name[0]) / 16;
    if (first == last)
        return (true);
    s->order[s->pairs] = (bridge_order_t){ s->name[last], s->name[first] };
    plan_forget();
    return ((bridge_set_order(s->w.h.w, s->order, s->pairs + 1)
        && strstr(plan_heard.error, "[order] contradicts itself: "))
        || kept_fail(t, "%s runs before %s, and after it: %s", s->name[first],
            s->name[last], plan_heard.error));
}

static bool fill(uint32_t turn, bool hears, rules_rng_t *r, rules_try_t *t)
{
    static words_t s;
    bool ok;

    memset(&s, 0, sizeof(s));
    s.count = WORDS_COUNTS[turn % 6];
    s.hears = hears;
    s.own = hears && turn / 6 % 2 == 0 ? 1 : 1u << turn % 3;
    draw(&s, r);
    ok = open_words(&s, t) && close_cycle(&s, t)
        && (hears ? hear(&s, r, t) : run(&s, t));
    plan_close(&s.w);
    return (ok);
}

/* The systems come first: a missed order of 2 writers is told at the load. */
bool kept_fill_words(uint32_t turn, rules_rng_t *r, rules_try_t *t)
{
    const bool far = plan_room.far;
    bool ok;

    plan_room.far = false;
    ok = fill(turn, false, r, t) && fill(turn, true, r, t);
    plan_room.far = far;
    return (ok);
}
