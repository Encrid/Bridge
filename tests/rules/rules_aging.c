/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_cut_test.h"
#include "rules_kept.h"

/*
** 2 worlds have the same history. The first one is young. The tick of the
** other one passes multiples of 2^29 while its marks exist. So the deltas of
** the old one hold the rows of the young one, and no other. Only the test
** build moves the tick far enough for marks that are older than 2^31 ticks:
** there each step is 2^26 ticks, and else 1. The last page of the index, the
** last reference, the last block of the heap and the last chunk of the arena are
** in use, and keep what the start gave them. In half of the seeds, each table
** is in use too. In half of the seeds, 36 rounds take nothing, so the last take
** gets older than 2^31 ticks. A system changes a text in place in the
** middle of them, about 2^31 ticks before the next take, and back just after
** that take. The next delta then holds that text.
*/
constexpr uint32_t AGING_TYPES = 6;
constexpr uint32_t AGING_PLAIN = 4;
constexpr uint32_t AGING_ENTITIES = 9;
constexpr uint32_t AGING_ALL = 160;
constexpr uint32_t AGING_HELD = 32;
constexpr uint32_t AGING_REFS = 4;
constexpr uint32_t AGING_TABLES = 2;
constexpr uint32_t AGING_SHARE = 1064;
constexpr uint32_t AGING_ROUNDS = 64;
constexpr uint32_t AGING_LAGS = 3;
constexpr uint32_t AGING_REST = 36;
constexpr uint32_t AGING_TURN = 19;
constexpr uint32_t AGING_STEP = 1u << 26;
constexpr uint32_t AGING_TEXT = 8;
constexpr uint32_t AGING_ROWS = 4;
constexpr uint32_t AGING_POOL = 6;

/* A head, 1 run for each reference, and the 2 lists of the first 64 ids. */
constexpr uint32_t AGING_POOL_MOST = 24 + 40 * AGING_REFS + 8 + 8 * 64;
constexpr uint32_t AGING_SEEN = 64;

static const char ME[] = "pa:one@0.1.0";

typedef struct {
    plan_world_t w;
    uint32_t step;
    uint32_t tables;
    bool rests;
    uint32_t types[AGING_TYPES];
    uint64_t ids[AGING_ALL - AGING_HELD];
    int64_t takes[AGING_ROUNDS + 1];
} aging_t;

static void set_full(host_t *h, void *ud)
{
    const uint32_t *tables = ud;

    if (*tables) {
        h->cfg.budget.tables = *tables;
        h->cfg.budget.sparse_sets = 1;
    }
    h->cfg.budget.entities = AGING_ALL;
    h->cfg.budget.references = AGING_REFS;
    h->cfg.budget.persistent = AGING_SHARE;
}

static void state_share(bridge_module_config_t *c, [[maybe_unused]] void *ud)
{
    c->persistent = AGING_SHARE;
    c->max_system_failures = UINT32_MAX;
}

/* The value of a type: a number, then a string or a reference to an entity. */
typedef struct {
    alignas(8) uint32_t v[2];
    bridge_text_t name;
    char text[8];
} aging_value_t;

static bridge_edit_t make_edit(const aging_t *s, uint32_t type, uint32_t e,
    uint32_t number, aging_value_t *v)
{
    *v = (aging_value_t){ .v = { number }, .text = "abcdefg" };
    memcpy(v->text, &number, sizeof(number));
    v->name = (bridge_text_t){ offsetof(aging_value_t, text), 8 };
    if (type == AGING_PLAIN + 1)
        memcpy(v->v, &s->ids[number % AGING_ENTITIES], 8);
    return ((bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[type], s->ids[e],
        v });
}

/*
** The world holds as many entities as it can. The first ones get each type,
** and 40 of the last ones go.
*/
static bool fill(aging_t *s)
{
    constexpr uint32_t MADE = AGING_ALL - AGING_HELD;
    aging_value_t v[AGING_ENTITIES * AGING_TYPES];
    bridge_edit_t e[AGING_ENTITIES * AGING_TYPES];
    uint32_t n = 0;
    bool ok = true;

    for (uint32_t i = 0; ok && i < MADE; i += AGING_HELD)
        ok = !bridge_spawn(s->w.h.w, ME, s->ids + i, AGING_HELD)
            && !bridge_run_phase(s->w.h.w, "update");
    for (uint32_t i = 0; i < AGING_ENTITIES * AGING_TYPES; i++)
        if (i % AGING_TYPES <= AGING_PLAIN || i / AGING_TYPES < AGING_REFS) {
            e[n] = make_edit(s, i % AGING_TYPES, i / AGING_TYPES, i, &v[n]);
            n++;
        }
    ok = ok && !bridge_write(s->w.h.w, ME, e, n);
    for (n = 0; n < 40; n++)
        e[n] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[MADE - 1 - n],
            nullptr };
    return (ok && !bridge_write(s->w.h.w, ME, e, n));
}

/* The text that only the system changes is a singleton, and in the heap. */
static bool put_text(aging_t *s)
{
    struct {
        bridge_text_t name;
        char text[AGING_TEXT];
    } v = { { sizeof(bridge_text_t), AGING_TEXT }, "abcdefg" };
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
        "pa:Text"), 0, &v };

    return (!bridge_write(s->w.h.w, ME, &e, 1));
}

static bool open_world(aging_t *s, uint32_t tick, rules_try_t *t)
{
    static const uint32_t STORAGES[AGING_PLAIN] = { 1, 1, 2, 4 };
    const plan_module_t m = { .identity = ME, .file = "planned",
        .spawns = AGING_HELD, .state = state_share };
    char name[16];
    plan_t p = {};

    plan_add(&p, "t 1 %u 8 4 pa:Text { bridge_text_t name; }",
        (uint32_t)BRIDGE_SINGLETON);
    for (uint32_t k = 0; k < AGING_PLAIN; k++)
        plan_add(&p, "t 1 %u 4 4 pa:T%u { uint32_t v; }", STORAGES[k], k);
    plan_add(&p, "t 1 1 16 4 pa:T4 { uint32_t v; uint32_t w; bridge_text_t "
        "name; }");
    plan_add(&p, "t 1 1 8 8 pa:T5 { bridge_ref_clear_t to; }");
    plan_add(&p, "m %u 1", AGING_SHARE);
    plan_add(&p, "s present 0.2.3 - -");
    plan_add(&p, "w 0 0 1");
    s->w = (plan_world_t){ .wide = true, .set = set_full,
        .ud = &s->tables };
    (void)cut_ticks(s->step);
    if (plan_open(&s->w) || plan_load(&s->w, &p, &m))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    for (uint32_t k = 0; k < AGING_TYPES; k++) {
        (void)snprintf(name, sizeof(name), "pa:T%u", k);
        s->types[k] = plan_find_type(s->w.h.w, name);
    }
    if (!fill(s) || !put_text(s))
        return (kept_fail(t, "no full world: %s", plan_heard.error));
    if (tick && !kept_pass(&s->w, tick, t))
        return (false);
    return (!bridge_run_phase(s->w.h.w, "update") || kept_fail(t,
        "no first phase: %s", plan_heard.error));
}

/*
** 0 to 2 edits of a small part of the entities, and at times a spawn. The
** strings and the references change in the first 3 entities only. While the
** text of the system waits for a take, no other string changes.
*/
static bool play(aging_t *s, uint64_t draw, bool waits)
{
    rules_rng_t r = { draw };
    bridge_edit_t e[2];
    aging_value_t values[2];
    uint64_t id;
    const uint32_t n = rules_below(&r, 3);
    bool ok = rules_below(&r, 4) || !bridge_spawn(s->w.h.w, ME, &id, 1);

    for (uint32_t i = 0; i < n; i++) {
        const uint32_t drawn = rules_below(&r, AGING_TYPES);
        const uint32_t k = waits && drawn == AGING_PLAIN ? 0 : drawn;
        const uint32_t e_at = k >= AGING_PLAIN || rules_below(&r, 6)
            ? rules_below(&r, 3) : rules_below(&r, AGING_ENTITIES);

        e[i] = make_edit(s, k, e_at, (uint32_t)rules_next(&r), &values[i]);
        if (!rules_below(&r, 3)) {
            e[i].kind = BRIDGE_EDIT_DETACH;
            e[i].value = nullptr;
        }
    }
    return (ok && (!n || !bridge_write(s->w.h.w, ME, e, n))
        && !bridge_run_phase(s->w.h.w, "update"));
}

/*
** The sections have the same lengths, and the rows the same bytes. Only the
** first entities have references, so a delta never holds the lists of all.
*/
static bool judge_delta(aging_t s[2], uint32_t round, uint32_t from,
    rules_try_t *t)
{
    rules_bytes_t d[2];
    uint64_t at[2];
    uint64_t len[2];
    bool ok = true;

    for (uint32_t i = 0; i < 2; i++)
        d[i] = rules_take(s[i].w.h.w, s[i].takes[from]);
    for (uint32_t id = 0; ok && id < RULES_SECTIONS; id++) {
        for (uint32_t i = 0; i < 2; i++)
            len[i] = rules_section(d[i], id, &at[i]);
        ok = len[0] == len[1] && (id != AGING_ROWS || (at[0] && at[1]
            && !memcmp(d[0].at + at[0], d[1].at + at[1], len[0] + 16)));
        if (!ok)
            (void)kept_fail(t, "round %u, since round %u: section %u of the "
                "delta has %llu bytes in a young world, and %llu in an old "
                "one, or other rows", round, from, id + 1,
                (unsigned long long)len[0], (unsigned long long)len[1]);
        if (ok && id == AGING_POOL && len[0] > AGING_POOL_MOST)
            ok = kept_fail(t, "round %u, since round %u: the references of "
                "the delta have %llu bytes, and %u are enough", round, from,
                (unsigned long long)len[0], AGING_POOL_MOST);
    }
    free(d[0].at);
    free(d[1].at);
    return (ok);
}

static bool judge_list(aging_t s[2], uint32_t round, uint32_t from,
    rules_try_t *t)
{
    bridge_changed_t list[2][AGING_SEEN] = {};
    int n[2];

    for (uint32_t i = 0; i < 2; i++)
        n[i] = bridge_read_changes(s[i].w.h.w, (uint32_t)s[i].takes[from],
            list[i], AGING_SEEN);
    return ((n[0] == n[1] && !memcmp(list[0], list[1], sizeof(list[0])))
        || kept_fail(t, "round %u, since round %u: a young world lists %d "
            "changes, and an old one %d, or others", round, from, n[0],
            n[1]));
}

static bool play_round(aging_t s[2], uint32_t round, uint64_t draw,
    rules_try_t *t)
{
    const uint32_t lag = 1 + (uint32_t)(draw >> 40) % AGING_LAGS;
    const uint32_t from = round > lag ? round - lag : 0;
    const bool rests = s[0].rests && round - AGING_LAGS < AGING_REST;
    const bool waits = s[0].rests && round >= AGING_TURN && round <= AGING_LAGS
        + AGING_REST;
    const bool turns = round == AGING_TURN || round == AGING_LAGS + AGING_REST
        + 1;

    for (uint32_t i = 0; i < 2; i++) {
        (void)cut_ticks(s[i].step);
        if (!play(&s[i], draw, waits) || (turns && bridge_run_phase(s[i].w.h.w,
            "present")))
            return (kept_fail(t, "no round: %s", plan_heard.error));
    }
    for (uint32_t i = 0; i < 2; i++)
        s[i].takes[round] = bridge_read_tick(s[i].w.h.w);
    return (rests || (judge_delta(s, round, from, t)
        && judge_list(s, round, from, t)));
}

/* A world that tracks no change gets as old, and it keeps its value. */
static bool try_untracked(uint32_t tick, rules_try_t *t)
{
    static plan_world_t w;
    const plan_module_t m = { .identity = ME, .file = "planned" };
    const uint32_t value = tick;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &value };
    uint32_t is = 0;
    plan_t p = {};
    bool ok;

    w = (plan_world_t){ .wide = true, .untracked = true };
    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    ok = !plan_open(&w) && !plan_load(&w, &p, &m)
        && !bridge_spawn(w.h.w, ME, &e.id, 1);
    e.type = ok ? plan_find_type(w.h.w, "pa:T0") : 0;
    ok = ok && !bridge_write(w.h.w, ME, &e, 1);
    ok = (ok || kept_fail(t, "no untracked world: %s", plan_heard.error))
        && kept_pass(&w, tick | 1u << 29, t);
    ok = ok && ((bridge_read_value(w.h.w, e.id, e.type, (bridge_buffer_t){
        &is, sizeof(is) }) == 1 && is == value) || kept_fail(t,
            "an untracked world has the value %u, not %u", is, value));
    plan_close(&w);
    return (ok);
}

/*
** The age of a world changes nothing that it tells: docs/extern/bridge.h.md,
** *bridge_take_delta* and *bridge_read_changes*.
*/
bool rules_aging(rules_try_t *t)
{
    static aging_t s[2];
    rules_rng_t r = { t->seed ^ 0x6a09e667f3bcc909ull };
    const bool far = cut_ticks(1);
    const uint32_t near = (1 + rules_below(&r, 8)) * (1u << 29) - 1
        - rules_below(&r, AGING_ROUNDS);
    bool ok;

    /* It judges the marks of the rows, which an apply drops. */
    inputs_stay();
    memset(s, 0, sizeof(s));
    s[0].step = 1;
    s[0].tables = rules_below(&r, 2) * AGING_TABLES;
    s[0].rests = rules_below(&r, 2);
    s[1].tables = s[0].tables;
    s[1].step = far ? AGING_STEP : 1;
    ok = open_world(&s[0], 0, t) && open_world(&s[1], far ? 0 : near, t);
    if (ok && far && bridge_read_tick(s[1].w.h.w) <= bridge_read_tick(
        s[0].w.h.w) + AGING_STEP)
        ok = kept_fail(t, "a step of %u ticks gives no old world",
            AGING_STEP);
    for (uint32_t i = 0; ok && i < 2; i++)
        s[i].takes[0] = bridge_read_tick(s[i].w.h.w);
    for (uint32_t i = 1; ok && i <= AGING_ROUNDS; i++)
        ok = play_round(s, i, rules_next(&r), t);
    (void)cut_ticks(1);
    ok = ok && try_untracked(near, t);
    plan_close(&s[0].w);
    plan_close(&s[1].w);
    return (ok);
}
