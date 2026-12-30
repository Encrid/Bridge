/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "../modules/played.h"
#include "rules_inputs.h"
#include "rules_olds.h"

/*
** A reload while the changes of observers wait. It runs their barrier first, so
** it is equal to a phase of no system and then the same reload. 1 draw runs in 2
** worlds, and the second one runs this phase. Each step of both gives the same:
** the result, the records in their order, and the checksum of the world.
**
** The waiting changes destroy, attach, detach and clone. A destroy can have a
** cascade and leave husks, and with few tables a holder has no room to go. Each
** run of an observer can trigger the next one, up to a depth, so a chain can be
** longer than the passes. Then the reload is refused, and it is equal to the
** phase alone. No module has a limit of failures: a full world stops none of
** them in the middle of a chain. In some draws, 1 failure of an observer stops the
** world in the barrier of the reload. Then the reload is refused, as it is of
** another module. The observer makes no call, which could fail before.
*/
constexpr uint32_t WAITS_IDS = 6;
constexpr uint32_t WAITS_TYPES = 5;
constexpr uint32_t WAITS_DEEP = 5;
constexpr uint32_t WAITS_CALLS = 6;
constexpr uint32_t WAITS_STEPS = 16;
constexpr uint32_t WAITS_HELD = 2;
constexpr uint32_t WAITS_MANY = 60;

/* The layout of pa:Held has 2 references, and 1 of them cascades. */
constexpr uint32_t WAITS_LAYOUT = 3;

static const char *const NAMES[WAITS_TYPES] = { "pa:Grow", "pa:Kept",
    "pa:Held", "pa:One", "pa:Two" };
static const char *const GRANTS[2] = { "pa:Go", "pa:Kept" };
static const char OF_NONE[] = "pz:none@0.1.0";
static const int64_t SHARE = 64;
static const char STOPPED[] = "its reload failed after its old instance";
static const char CHAIN[] = "the observers of its barrier queued changes again";

typedef struct {
    int got;
    uint64_t sum;
    uint64_t heard;
    char error[PLAN_LINE];
} waits_step_t;

/* 4 numbers for each call of tests/modules/planned_play.c. */
typedef struct {
    uint32_t w[WAITS_CALLS][4];
    uint32_t count;
} waits_calls_t;

typedef struct {
    plan_world_t w;
    uint32_t tables;
    uint32_t start[WAITS_IDS][WAITS_TYPES];
    uint32_t depth;
    waits_calls_t runs[2][WAITS_DEEP];
    waits_calls_t ends;
    waits_calls_t next;
    uint32_t storage[2];
    bool side;
    bool grouped;
    bool grows;
    bool drops;
    bool back;
    bool left;
    bool exact;
    bool stops;
    uint64_t made[WAITS_IDS + 1];
    bool turned;
    bool phased;
    waits_step_t steps[2][WAITS_STEPS];
    uint32_t step;
} waits_t;

static void set_budget(host_t *h, void *ud)
{
    const waits_t *x = ud;

    h->cfg.budget.tables = x->tables;
}

static void add_call(waits_calls_t *c, uint32_t op, uint32_t turn,
    uint32_t type, uint32_t seed)
{
    const uint32_t w[4] = { op, turn, type, seed };

    if (c->count < WAITS_CALLS)
        memcpy(c->w[c->count++], w, sizeof(w));
}

/* A type has the place after pa:Go. The first entity goes the most. */
static void draw_calls(waits_calls_t *c, rules_rng_t *r, uint32_t most)
{
    static const uint32_t OPS[8] = { PLAYED_ATTACH, PLAYED_ATTACH,
        PLAYED_ATTACH, PLAYED_DETACH, PLAYED_CLONE, PLAYED_DESTROY,
        PLAYED_DESTROY, PLAYED_SPAWN };

    for (uint32_t n = rules_below(r, most + 1); n; n--) {
        const uint32_t op = OPS[rules_below(r, 8)];

        add_call(c, op, op == PLAYED_DESTROY && rules_below(r, 2) ? 1
            : 1 + rules_below(r, WAITS_IDS), op == PLAYED_CLONE ? 1
            : 1 + rules_below(r, WAITS_TYPES), 1 + rules_below(r, 1000));
    }
}

/* A seed of pa:Held whose cascade field names an entity, or 0 for none. */
static uint32_t find_seed(rules_rng_t *r, uint32_t names)
{
    const uint64_t ids[WAITS_IDS + 1] = { 0, 1, 2, 3, 4, 5, 6 };
    uint8_t value[PLAYED_SIZE];
    uint32_t seed;

    do {
        seed = 1 + rules_below(r, 1000);
        played_fill(value, &PLAYED[WAITS_LAYOUT], seed, ids, WAITS_IDS + 1);
    } while (memcmp(value + 8, &ids[names], sizeof(*ids)));
    return (seed);
}

/*
** The first entity goes, and so do 2 others by a cascade. The first of them would
** leave a husk, for which no table is free, so it stays. The second one then frees
** a table. The husk and the move of pa:Grow both want this table. Another entity
** keeps the table that the husk would leave. The shutdown can destroy both.
*/
static void lean_left(waits_t *x, rules_rng_t *r)
{
    memset(x->start, 0, sizeof(x->start));
    memset(x->runs, 0, sizeof(x->runs));
    x->start[0][3] = 1;
    x->start[1][1] = 1;
    x->start[1][2] = find_seed(r, 1);
    x->start[2][2] = find_seed(r, 1);
    x->start[4][1] = 1;
    x->start[4][2] = find_seed(r, 0);
    x->start[3][0] = 1 + rules_below(r, 1000);
    x->storage[0] = BRIDGE_TABLE;
    x->storage[1] = BRIDGE_TABLE;
    x->depth = 0;
    x->tables = 0;
    x->grows = true;
    x->back = true;
    add_call(&x->runs[0][0], PLAYED_SPAWN, 0, 0, 0);
    add_call(&x->runs[0][0], PLAYED_DESTROY, 1, 0, 0);
    x->ends = (waits_calls_t){};
    x->side = true;
    x->exact = true;
    x->left = rules_below(r, 2);
    for (uint32_t turn = 2; x->left && turn < 4; turn++)
        add_call(&x->ends, PLAYED_DESTROY, turn, 0, 0);
}

/*
** pa:Grow keeps its tables, and moves. Then the shutdown can take the last table,
** by 3 entities that each get a type. In 1 of 3 it is silent, and pa:One needs a
** table more before it: some entities of 1 table have it, in a sparse set.
*/
static void lean_last(waits_t *x, rules_rng_t *r)
{
    const bool silent = !rules_below(r, 3);

    x->tables = 0;
    x->storage[0] = silent ? BRIDGE_SPARSE_SET : BRIDGE_TABLE;
    x->storage[1] = BRIDGE_TABLE;
    x->grows = true;
    x->side = true;
    x->ends = (waits_calls_t){};
    for (uint32_t n = 0; !silent && n < 3; n++)
        add_call(&x->ends, PLAYED_ATTACH, 1 + rules_below(r, WAITS_IDS),
            1 + rules_below(r, WAITS_TYPES), 1 + rules_below(r, 1000));
    if (!silent)
        return;
    x->exact = true;
    x->depth = 0;
    memset(x->runs, 0, sizeof(x->runs));
    add_call(&x->runs[0][0], PLAYED_SPAWN, 0, 0, 0);
    memset(x->start, 0, sizeof(x->start));
    for (uint32_t e = 0; e < WAITS_IDS; e++) {
        x->start[e][1] = 1;
        x->start[e][3] = e % 2;
    }
}

/*
** Each run of the observer makes an entity first. state_runs gives it pa:Go, which
** triggers the next run, or another type in the last run. So each run leaves a
** change. An entity of the start often has the types of the one before it.
*/
static void draw(waits_t *x, rules_rng_t *r)
{
    static const bridge_order_t ORDER[1] = { { "pa:one:oa", "pb:two:oa" } };
    const uint32_t lean = rules_below(r, 4);

    *x = (waits_t){ .w = { .wide = true, .roomy = true, .set = set_budget,
        .order = ORDER, .order_count = 1,
        .passes = 1 + rules_below(r, 3) }, .tables = rules_below(r, 3)
        ? WAITS_MANY : 0, .depth = rules_below(r, 2) ? 0
        : rules_below(r, WAITS_DEEP), .side = rules_below(r, 3),
        .grouped = rules_below(r, 2), .grows = rules_below(r, 4),
        .drops = !rules_below(r, 4),
        .back = rules_below(r, 2) };
    x->storage[0] = 1 + rules_below(r, 3);
    x->storage[1] = rules_below(r, 2) ? x->storage[0] : 1 + rules_below(r, 3);
    x->grouped = x->grouped && x->side;
    for (uint32_t e = 0; e < WAITS_IDS; e++) {
        const bool same = e > 1 && rules_below(r, 2);

        for (uint32_t k = 0; k < WAITS_TYPES; k++)
            x->start[e][k] = (same ? !x->start[e - 1][k]
                : rules_below(r, 2 + (k == WAITS_HELD)) != 0) ? 0
                : 1 + rules_below(r, 1000);
    }
    for (uint32_t k = 0; k <= x->depth; k++) {
        add_call(&x->runs[0][k], PLAYED_SPAWN, 0, 0, 0);
        draw_calls(&x->runs[0][k], r, WAITS_CALLS - 2);
        draw_calls(&x->runs[1][k], r, 2);
    }
    if (rules_below(r, 2))
        draw_calls(&x->ends, r, 2);
    draw_calls(&x->next, r, 2);
    if (lean == 0)
        lean_left(x, r);
    if (lean == 1)
        lean_last(x, r);
    x->stops = x->w.passes <= x->depth && 2 * x->w.passes > x->depth + 1
        && !x->grouped && rules_below(r, 2);
    if (x->stops)
        memset(x->runs[1], 0, sizeof(x->runs[1]));
}

static void state_calls(plan_t *p, uint32_t actor, uint32_t run,
    const waits_calls_t *c)
{
    char line[PLAN_LINE] = "";
    int len = 0;

    for (uint32_t n = 0; n < c->count; n++)
        len += snprintf(line + len, sizeof(line) - (size_t)len,
            "%s%u,%u,%u,%u", len ? "," : "", c->w[n][0], c->w[n][1],
            c->w[n][2], c->w[n][3]);
    if (len)
        plan_add(p, "c %u %u %s", actor, run, line);
}

/* The turns of the module: the entities of the start, and then its own ones. */
static void state_runs(const waits_t *x, plan_t *p)
{
    uint32_t made = WAITS_IDS;

    for (uint32_t k = 0; k <= x->depth; k++) {
        waits_calls_t c = x->runs[0][k];
        const uint32_t first = made + 1;

        for (uint32_t n = 0; n < c.count; n++)
            made += c.w[n][0] == PLAYED_SPAWN || c.w[n][0] == PLAYED_CLONE;
        add_call(&c, PLAYED_ATTACH, first, k < x->depth ? 0 : 4, 0);
        state_calls(p, 2, k + 1, &c);
    }
}

static void state_ids(const waits_t *x, plan_t *p)
{
    char line[PLAN_LINE];
    int len = 0;

    for (uint32_t k = 1; k <= WAITS_IDS; k++)
        len += snprintf(line + len, sizeof(line) - (size_t)len, "%s%u,%u",
            len ? "," : "", (uint32_t)(x->made[k] >> 32),
            (uint32_t)x->made[k]);
    plan_add(p, "i %s", line);
}

/*
** The module of the reload. Its observer oa hears pa:Go, which is not in a table
** and so has always room. The observer ob hears 2 of the types that wait.
*/
static void state_first(const waits_t *x, plan_t *p, bool next)
{
    const bool grown = next && x->grows;

    *p = (plan_t){};
    plan_add(p, "t 1 %u 4 4 pa:Go { uint32_t a; }",
        (uint32_t)BRIDGE_SPARSE_SET);
    plan_add(p, "t 129 %u %u 4 pa:Grow { uint32_t a;%s }", x->storage[0],
        grown ? 8 : 4, grown ? " uint32_t m;" : "");
    plan_add(p, "t 137 1 4 4 pa:Kept { uint32_t a; }");
    plan_add(p, "t %u 1 24 8 pa:Held %s", 1 + 128 * WAITS_LAYOUT,
        PLAYED[WAITS_LAYOUT].desc);
    plan_add(p, "t 129 %u 4 4 pa:One { uint32_t a; }", x->storage[next]);
    if (!next || !x->drops)
        plan_add(p, "t 129 1 4 4 pa:Two { uint32_t a; }");
    plan_add(p, "s update 1.1.1,2.1.3 - -");
    plan_add(p, "s update 2.1.1,3.1.2 - -");
    plan_add(p, "o %u 0.1.1 - 0,1,2,3,4%s -", (uint32_t)BRIDGE_ON_ATTACH,
        next && x->drops ? "" : ",5");
    plan_add(p, "o %u 1.1.1 - - -", (uint32_t)BRIDGE_ON_ATTACH);
    plan_add(p, "o %u 2.1.1 - - -", (uint32_t)BRIDGE_ON_ATTACH);
}

/* The other module hears the same, and its changes wait too. */
static void state_second(const waits_t *x, plan_t *p, bool next)
{
    *p = (plan_t){};
    plan_add(p, "f pa:Go 4");
    plan_add(p, "f pa:Kept 4");
    plan_add(p, "s update 1.1.1 - -");
    plan_add(p, "o %u 0.1.1 - 1 -", (uint32_t)BRIDGE_ON_ATTACH);
    plan_add(p, "o %u 1.1.1 - - -", (uint32_t)BRIDGE_ON_ATTACH);
    state_ids(x, p);
    if (!next && x->stops)
        plan_add(p, "r 1 0 %s1", &"0,0,0,"[2 * (3 - x->w.passes)]);
    for (uint32_t k = 0; !next && k <= x->depth; k++) {
        waits_calls_t c = x->runs[1][k];

        for (uint32_t n = 0; n < c.count; n++)
            c.w[n][2] = 1;
        state_calls(p, 2, k + 1, &c);
    }
}

static void share(bridge_module_config_t *cfg, void *ud)
{
    cfg->persistent = *(const int64_t *)ud;
}

static plan_module_t name_module(const waits_t *x, uint32_t i, bool next)
{
    plan_module_t m = plan_pair(i, next);

    m.guarded = x->side || i;
    m.reload = false;
    m.failures = i && x->stops ? 1 : BRIDGE_NO_LIMIT;
    m.fails = i && x->stops;
    m.grants = GRANTS;
    m.grant_count = 2;
    m.state = share;
    m.ud = (void *)(uintptr_t)&SHARE;
    return (m);
}

/* False without room for the type. */
static bool attach(waits_t *x, const char *name, uint64_t id, uint32_t seed)
{
    uint8_t value[PLAYED_SIZE];
    const uint32_t type = plan_find_type(x->w.h.w, name);
    const bool held = !strcmp(name, NAMES[WAITS_HELD]);

    played_fill(value, &PLAYED[held ? WAITS_LAYOUT : 1], seed, x->made,
        WAITS_IDS + 1);
    return (!bridge_write(x->w.h.w, plan_who[0], &(bridge_edit_t){
        BRIDGE_EDIT_ATTACH, type, id, value }, 1) && bridge_read_value(
        x->w.h.w, id, type, (bridge_buffer_t){}) == 1);
}

/* The start makes the entities. After the last write, the changes wait. */
static bool open(waits_t *x)
{
    plan_module_t m = name_module(x, 0, false);
    static plan_t p;
    uint32_t n = 1;
    uint64_t id;
    bool ok;

    x->w.ud = x;
    state_first(x, &p, false);
    plan_add(&p, "c 6 1 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0");
    state_runs(x, &p);
    state_calls(&p, 7, 1, &x->ends);
    plan_forget();
    if (plan_open(&x->w))
        return (false);
    inputs_name_dead();
    ok = !plan_load(&x->w, &p, &m);
    for (uint32_t h = 0; h < plan_heard.count && n <= WAITS_IDS; h++)
        if (!strcmp(plan_heard.r[h].text, "made"))
            x->made[n++] = (uint64_t)plan_heard.r[h].arg[0] << 32
                | plan_heard.r[h].arg[1];
    m = name_module(x, 1, false);
    state_second(x, &p, false);
    ok = ok && n > WAITS_IDS && !plan_load(&x->w, &p, &m);
    for (uint32_t e = 0; e < WAITS_IDS; e++)
        for (uint32_t n = 0; n < WAITS_TYPES; n++) {
            const uint32_t k = x->back ? WAITS_TYPES - 1 - n : n;

            ok = ok && (!x->start[e][k] || attach(x, NAMES[k], x->made[e + 1],
                x->start[e][k]));
        }
    return (ok && !bridge_spawn(x->w.h.w, plan_who[0], &id, 1)
        && attach(x, OLDS_GO, id, 0));
}

static int reload(waits_t *x)
{
    static plan_t p[2];
    plan_module_t m[2];
    int got;

    for (uint32_t i = 0; i < 2; i++) {
        m[i] = name_module(x, i, !x->turned);
        m[i].reload = true;
    }
    state_first(x, &p[0], true);
    state_ids(x, &p[0]);
    if (x->next.count)
        plan_add(&p[0], "c 6 1 %u,0,0,0,%u,%u,2,%u", PLAYED_SPAWN,
            PLAYED_ATTACH, 1 + x->next.w[0][1], x->next.w[0][3]);
    state_second(x, &p[1], true);
    got = plan_reload(&x->w, p, m, x->grouped ? 2 : 1);
    x->turned ^= !got;
    return (got);
}

/*
** A call that its config alone refuses changes nothing, also while changes wait.
** 1 module of the list, or the last of 2, names no loaded module, states a
** smaller share of the arena than it has, or states 1 that has no room.
*/
static bool misstate(waits_t *x, rules_try_t *t)
{
    static int64_t wrong[4] = { SHARE, SHARE - 1, 1 << 20, 1ll << 40 };
    const uint32_t last = x->grouped;
    uint64_t sums[2] = {};
    plan_t p[2] = {};
    plan_module_t m[2];
    bool ok = !bridge_checksum(x->w.h.w, &sums[0]);

    for (uint32_t k = 0; ok && k < 4; k++) {
        for (uint32_t i = 0; i <= last; i++)
            m[i] = name_module(x, i, true);
        m[last].ud = &wrong[k];
        m[last].identity = k ? m[last].identity : OF_NONE;
        ok = plan_reload(&x->w, p, m, last + 1)
            || kept_fail(t, "wrong config %u is reloaded", k);
        ok = ok && !bridge_checksum(x->w.h.w, &sums[1]);
        ok = ok && (sums[0] == sums[1] || kept_fail(t, "a reload that its "
            "config %u refuses changes the world: %s", k, plan_heard.error));
    }
    return (ok);
}

static uint64_t mix(uint64_t sum, const void *at, size_t len)
{
    const uint8_t *p = at;

    for (size_t i = 0; i < len; i++)
        sum = (sum ^ p[i]) * 0x100000001b3ull;
    return (sum);
}

/* The record of the refusal for a chain is the 1 thing that the phase lacks. */
static void note(waits_t *x, int got, bool chained)
{
    waits_step_t *s = &x->steps[x->phased][x->step++];

    *s = (waits_step_t){ .got = got, .heard = 1 };
    (void)bridge_checksum(x->w.h.w, &s->sum);
    for (uint32_t h = 0; h < plan_heard.count && h < PLAN_HEARD; h++) {
        const plan_record_t *r = &plan_heard.r[h];

        if (strstr(r->text, CHAIN))
            continue;
        s->heard = mix(s->heard, r->text, strlen(r->text));
        s->heard = mix(s->heard, r->identity, strlen(r->identity));
        s->heard = mix(s->heard, r->arg, sizeof(r->arg));
    }
    if (!chained)
        memcpy(s->error, plan_heard.error, sizeof(s->error));
}

/*
** The changes of a chain wait before call n of a barrier, from 1, while fewer
** runs were made than the chain has. Each call makes as many as the passes.
*/
static bool waits(const waits_t *x, uint32_t n)
{
    return (n * x->w.passes <= x->depth + 1);
}

/* With many tables, no draw refuses the reload for another cause. */
static bool judge_reload(const waits_t *x, int got, bool chained,
    rules_try_t *t)
{
    const bool chain = got && plan_said(CHAIN);
    const bool room = got && plan_said("could not be moved");
    const bool stopped = got && plan_said(STOPPED);

    if (x->stops)
        return ((got && plan_said("the world has stopped"))
            || kept_fail(t, "a barrier that stops the world, and the reload "
            "gives %d: %s", got, plan_heard.error));
    if (chain != chained || (got && !chain && (!room
        || x->tables == WAITS_MANY)))
        return (kept_fail(t, "a reload with changes that wait gives %d: %s",
            got, plan_heard.error));
    if (stopped && x->side && !x->ends.count)
        return (kept_fail(t, "a shutdown that queues nothing stops a module: "
            "%s", plan_heard.error));
    return (!stopped || !x->side || plan_said("after the changes of its "
        "shutdown, what it keeps another way") || kept_fail(t, "the record does "
        "not blame the shutdown: %s", plan_heard.error));
}

/* A holder that a cascade reached is there still, and the shutdown ends it. */
static bool has_left(const waits_t *x)
{
    const uint32_t held = plan_find_type(x->w.h.w, NAMES[WAITS_HELD]);
    bool there = false;

    for (uint32_t n = 2; x->left && n < 4; n++)
        there |= bridge_read_value(x->w.h.w, x->made[n], held,
            (bridge_buffer_t){}) == 1;
    return (there);
}

static bool run(waits_t *x, uint32_t *ways, rules_try_t *t)
{
    uint32_t n = 1;
    bool ok = misstate(x, t);
    bool chained;
    int got = 1;

    while (ok && waits(x, n)) {
        chained = waits(x, ++n);
        plan_forget();
        got = x->phased ? bridge_run_phase(x->w.h.w, "present") : 1;
        ways[4] += x->phased && !chained && has_left(x);
        if (!x->phased || !chained)
            got = reload(x);
        ok = x->phased || judge_reload(x, got, chained, t);
        ways[chained] += !x->phased;
        if (!chained && got && !x->phased && x->side)
            ways[2 + plan_said(STOPPED)]++;
        note(x, chained ? 1 : got, chained);
    }
    for (uint32_t i = 0; ok && i < 3; i++) {
        plan_forget();
        note(x, i == 1 ? reload(x) : bridge_run_phase(x->w.h.w, "update"),
            false);
    }
    return (ok);
}

static bool judge_twins(const waits_t *x, rules_try_t *t)
{
    for (uint32_t i = 0; i < x->step; i++) {
        const waits_step_t *a = &x->steps[0][i];
        const waits_step_t *b = &x->steps[1][i];

        if (a->got != b->got || a->sum != b->sum || a->heard != b->heard
            || strcmp(a->error, b->error))
            return (kept_fail(t, "step %u of a reload with changes that wait is "
                "not as after a phase: %d and %d, checksums %u, records %u: "
                "%.60s: %.60s", i, a->got, b->got, a->sum == b->sum,
                a->heard == b->heard, a->error, b->error));
    }
    return (true);
}

/* A few tables: those that the start needs, or up to 2 more. */
static void find_tables(waits_t *x, rules_rng_t *r)
{
    const uint32_t more = x->exact ? 0 : rules_below(r, 3);
    bool ok = false;

    if (x->tables)
        return;
    while (!ok) {
        x->tables++;
        ok = open(x) || x->tables == WAITS_MANY;
        plan_close(&x->w);
    }
    x->tables += more;
}

bool olds_try_waits(rules_rng_t *r, uint32_t *ways, rules_try_t *t)
{
    static waits_t x;
    uint32_t steps = 0;
    bool ok = true;

    draw(&x, r);
    find_tables(&x, r);
    for (uint32_t i = 0; ok && i < 2; i++) {
        x.phased = i;
        x.turned = false;
        x.step = 0;
        if (!open(&x)) {
            plan_close(&x.w);
            return (kept_fail(t, "no world: %s", plan_heard.error));
        }
        ok = run(&x, ways, t);
        plan_close(&x.w);
        ok = ok && (!i || x.step == steps || kept_fail(t, "%u steps and %u",
            steps, x.step));
        steps = x.step;
    }
    ok = ok && judge_twins(&x, t);
    if (!ok)
        printf("olds: waits: tables %u, passes %u, depth %u, side %u, grouped "
            "%u, stops %u, grows %u, storage %u to %u, drops %u, ends %u\n", x.tables,
            x.w.passes, x.depth, x.side, x.grouped, x.stops,
            x.grows, x.storage[0],
            x.storage[1], x.drops, x.ends.count);
    return (ok);
}
