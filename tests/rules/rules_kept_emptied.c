/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

/*
** A world with few tables. In each step up to 3 entities take another set of
** types, and 1 barrier empties 1 table at most. The model holds the tables by
** their sets, as docs/extern/bridge.h.md, *The empty tables*, gives them. The
** table of a sparse set takes no id of the budget. A peer that takes the image
** sees the same entities, also when each table is in use. Another one lives as
** long as the world, and follows it by a delta over 1 step or more. Some of the
** types are tags. So the id of a table goes to a set with the same columns and
** other tags, and the peer must take that set too.
*/
constexpr uint32_t EMPTIED_TYPES = 6;
constexpr uint32_t EMPTIED_SPARSE = 2;
constexpr uint32_t EMPTIED_ENTITIES = 6;
constexpr uint32_t EMPTIED_STEPS = 64;
constexpr uint32_t EMPTIED_MOVES = 3;
constexpr uint32_t EMPTIED_SETS = 1u << (EMPTIED_TYPES - EMPTIED_SPARSE);

static const char ME[] = "pa:one@0.1.0";
static const char SEER[] = "pb:one@0.1.0";
static const char *const NAMES[EMPTIED_TYPES] = { "pa:A", "pa:B", "pa:C",
    "pa:D", "pa:S", "pa:T" };

typedef struct {
    plan_world_t w;
    uint32_t types[EMPTIED_TYPES];
    uint64_t ids[EMPTIED_ENTITIES];
    uint32_t has[EMPTIED_ENTITIES];
    uint32_t rows[EMPTIED_SETS];
    uint32_t age[EMPTIED_SETS];
    bool taken[EMPTIED_SETS];
    uint32_t tables;
    uint32_t keeps;
    uint32_t tags;
    int64_t since;
    uint32_t reached[4];
} emptied_t;

/* The entities of a step, and the types that each of them asks. */
typedef struct {
    uint32_t e[EMPTIED_MOVES];
    uint32_t want[EMPTIED_MOVES];
    uint32_t count;
} emptied_step_t;

static void set_emptied(host_t *h, void *ud)
{
    const emptied_t *s = ud;

    h->cfg.budget.tables = s->tables;
    h->cfg.budget.sparse_sets = EMPTIED_SPARSE;
    h->cfg.table_keep = s->keeps;
}

/*
** A module that declares only pa:A counts its entities by the bases of the
** columns, in each table. No table that takes the id of another keeps a base.
*/
static bool load_seer(emptied_t *s)
{
    const plan_module_t m = { .identity = SEER, .file = "planned-two",
        .reads = NAMES, .read_count = 1 };
    plan_t p = {};

    plan_add(&p, "f %s 4", NAMES[0]);
    plan_add(&p, "l 2");
    plan_add(&p, "s update 0.1.1 - -");
    return (!plan_load(&s->w, &p, &m));
}

static bool open_emptied(emptied_t *s, uint32_t tables, uint32_t keeps,
    uint32_t tags)
{
    const plan_module_t me = { .identity = ME, .file = "planned",
        .failures = BRIDGE_NO_LIMIT };
    plan_t p = {};

    *s = (emptied_t){ .tables = tables, .keeps = keeps, .tags = tags,
        .since = -1 };
    s->w = (plan_world_t){ .wide = true, .set = set_emptied, .ud = s };
    for (uint32_t k = 0; k < EMPTIED_TYPES; k++)
        plan_add(&p, tags >> k & 1 ? "t %u %u 0 1 %s "
            : "t %u %u 4 4 %s { uint32_t v; }", tags >> k & 1
            ? (uint32_t)BRIDGE_TAG : 1u, k < EMPTIED_TYPES - EMPTIED_SPARSE
            ? 1u : 2u, NAMES[k]);
    if (plan_open(&s->w) || plan_load(&s->w, &p, &me)
        || !load_seer(s)
        || bridge_spawn(s->w.h.w, ME, s->ids, EMPTIED_ENTITIES))
        return (false);
    for (uint32_t k = 0; k < EMPTIED_TYPES; k++)
        s->types[k] = plan_find_type(s->w.h.w, NAMES[k]);
    return (true);
}

/* The set whose table is empty for the most barriers, or 0. */
static uint32_t find_oldest(const emptied_t *s)
{
    uint32_t old = 0;

    for (uint32_t k = 1; k < EMPTIED_SETS; k++)
        if (s->age[k] > s->age[old])
            old = k;
    return (old);
}

/* Whether the world has a table of the set, with rows, empty or for a move. */
static bool has_table(const emptied_t *s, uint32_t set)
{
    return (s->rows[set] || s->age[set] || s->taken[set]);
}

/*
** Tells if the world has a table for the set, or room to make it. A table that
** a move of the step takes is no empty one, so it gives its place to none.
*/
static bool take_table(emptied_t *s, uint32_t set)
{
    uint32_t count = 0;
    uint32_t old;

    if (!set || has_table(s, set)) {
        s->reached[0] += s->age[set] != 0;
        s->age[set] = 0;
        s->taken[set] = true;
        return (true);
    }
    for (uint32_t k = 1; k < EMPTIED_SETS; k++)
        count += has_table(s, k);
    old = find_oldest(s);
    if (count == s->tables && !old)
        return (false);
    if (count == s->tables) {
        s->age[old] = 0;
        s->reached[1]++;
    }
    s->taken[set] = true;
    return (true);
}

/* A barrier frees each table that is empty for as long as the world keeps it. */
static void end_ages(emptied_t *s)
{
    for (uint32_t k = 1; k < EMPTIED_SETS; k++) {
        s->reached[3] += s->age[k] > 1 && s->age[k] >= s->keeps;
        s->age[k] = s->age[k] >= s->keeps ? 0 : s->age[k];
    }
}

/*
** The barrier gives each entity its types, or leaves it as it was. All of them
** find their tables first. Gives how many tables lose their last row.
*/
static uint32_t follow(emptied_t *s, const emptied_step_t *p)
{
    bool left[EMPTIED_SETS] = {};
    uint32_t gone = 0;
    uint32_t from;
    uint32_t to;

    memset(s->taken, 0, sizeof(s->taken));
    for (uint32_t i = 0; i < p->count; i++) {
        from = s->has[p->e[i]] % EMPTIED_SETS;
        to = p->want[i] % EMPTIED_SETS;
        if (from != to && !take_table(s, to)) {
            s->reached[2]++;
            continue;
        }
        s->has[p->e[i]] = p->want[i];
        left[from] |= from != to;
    }
    memset(s->rows, 0, sizeof(s->rows));
    for (uint32_t e = 0; e < EMPTIED_ENTITIES; e++)
        s->rows[s->has[e] % EMPTIED_SETS]++;
    s->rows[0] = 0;
    for (uint32_t k = 1; k < EMPTIED_SETS; k++) {
        s->age[k] += s->age[k] != 0;
        if (!left[k] || s->rows[k])
            continue;
        s->age[k] = 1;
        gone++;
    }
    end_ages(s);
    return (gone);
}

/* A barrier that moves no entity. */
static void pass_barrier(emptied_t *s)
{
    for (uint32_t k = 1; k < EMPTIED_SETS; k++)
        s->age[k] += s->age[k] != 0;
    end_ages(s);
}

/* The frame has 1 barrier. Its system runs before that, and tells what it sees. */
static bool run_seer(emptied_t *s, uint32_t step, rules_try_t *t)
{
    uint32_t carriers = 0;
    uint32_t seen = UINT32_MAX;

    for (uint32_t e = 0; e < EMPTIED_ENTITIES; e++)
        carriers += s->has[e] & 1;
    plan_forget();
    if (bridge_run_phase(s->w.h.w, "update"))
        return (kept_fail(t, "no phase: %s", plan_heard.error));
    for (uint32_t i = 0; i < plan_heard.count; i++)
        if (!strcmp(plan_heard.r[i].text, "carried"))
            seen = plan_heard.r[i].arg[0];
    pass_barrier(s);
    return (seen == carriers || kept_fail(t, "step %u: a module sees %u "
        "entities with '%s', and there are %u", step, seen, NAMES[0],
        carriers));
}

static bool write_sets(const emptied_t *s, const emptied_step_t *p)
{
    static const uint32_t VALUE = 7;
    bridge_edit_t edits[EMPTIED_MOVES * EMPTIED_TYPES];
    uint32_t n = 0;

    for (uint32_t i = 0; i < p->count; i++)
        for (uint32_t k = 0; k < EMPTIED_TYPES; k++)
            if ((s->has[p->e[i]] ^ p->want[i]) >> k & 1)
                edits[n++] = (bridge_edit_t){ p->want[i] >> k & 1
                    ? BRIDGE_EDIT_ATTACH : BRIDGE_EDIT_DETACH, s->types[k],
                    s->ids[p->e[i]], s->tags >> k & 1 ? nullptr : &VALUE };
    return (!bridge_write(s->w.h.w, ME, edits, n));
}

/*
** Different entities, each with another set than it has. Of 2 tables that 1
** barrier empties, no page says which is the oldest, so then 1 entity moves.
*/
static emptied_step_t draw_step(const emptied_t *s, rules_rng_t *r)
{
    emptied_step_t p = { .count = 1 + rules_below(r, EMPTIED_MOVES) };
    const uint32_t first = rules_below(r, EMPTIED_ENTITIES);
    emptied_t after = *s;

    for (uint32_t i = 0; i < p.count; i++) {
        p.e[i] = (first + i) % EMPTIED_ENTITIES;
        p.want[i] = (s->has[p.e[i]] + 1 + rules_below(r, (1u
            << EMPTIED_TYPES) - 1)) % (1u << EMPTIED_TYPES);
    }
    if (follow(&after, &p) > 1)
        p.count = 1;
    return (p);
}

static uint32_t read_set(const emptied_t *s, uint32_t table)
{
    uint32_t types[EMPTIED_TYPES];
    const int n = bridge_table_types(s->w.h.w, table, types, EMPTIED_TYPES);
    uint32_t set = 0;

    for (int i = 0; i < n; i++)
        for (uint32_t k = 0; k < EMPTIED_TYPES; k++)
            set |= (uint32_t)(s->types[k] == types[i]) << k;
    return (set);
}

/* Each table of the world is one of the model, and the other way around. */
static bool judge_emptied(const emptied_t *s, uint32_t step, rules_try_t *t)
{
    bridge_table_row_t rows[EMPTIED_SETS];
    const int n = bridge_list_tables(s->w.h.w, rows, EMPTIED_SETS);
    uint32_t owed = 0;
    uint32_t set;

    for (uint32_t e = 0; e < EMPTIED_ENTITIES; e++)
        for (uint32_t k = 0; k < EMPTIED_TYPES; k++)
            if (bridge_read_value(s->w.h.w, s->ids[e], s->types[k],
                (bridge_buffer_t){}) != (int)(s->has[e] >> k & 1))
                return (kept_fail(t, "step %u: entity %u has not the types "
                    "%x", step, e, s->has[e]));
    for (uint32_t k = 1; k < EMPTIED_SETS; k++)
        owed += s->rows[k] || s->age[k];
    for (int i = 0; i < n && i < (int)EMPTIED_SETS; i++) {
        set = read_set(s, rows[i].table);
        if (set >= EMPTIED_SETS || rows[i].rows != s->rows[set]
            || rows[i].kept != (s->age[set] != 0))
            return (kept_fail(t, "step %u: the table of the types %x has %u "
                "rows, and it is empty for %u barriers in the model", step,
                set, rows[i].rows, s->age[set]));
    }
    return (n == (int)owed || kept_fail(t, "step %u: %d tables, and the "
        "model has %u", step, n, owed));
}

/* The peer of the world counts the same entities by the tables that it has. */
static bool follow_peer(emptied_t *s, uint32_t step, rules_try_t *t)
{
    static emptied_t peer;
    bool ok = open_emptied(&peer, s->tables, s->keeps, s->tags)
        || kept_fail(t, "no peer: %s", plan_heard.error);

    ok = ok && kept_carry(&s->w, &peer.w, -1, t);
    memcpy(peer.has, s->has, sizeof(peer.has));
    ok = ok && run_seer(&peer, step, t);
    plan_close(&peer.w);
    return (ok);
}

/* The first carry gives the whole image, and each later one a delta. */
static bool follow_mate(emptied_t *s, emptied_t *mate, rules_try_t *t)
{
    const bool ok = kept_carry(&s->w, &mate->w, s->since, t);

    s->since = bridge_read_tick(s->w.h.w);
    return (ok);
}

/*
** The module that counts declares no type of its own, so its unload removes
** none. It has 1 barrier, and that frees only the tables whose time is over.
*/
static bool drop_seer(emptied_t *s, uint32_t *kept, rules_try_t *t)
{
    if (bridge_unload(s->w.h.w, SEER))
        return (kept_fail(t, "no unload: %s", plan_heard.error));
    pass_barrier(s);
    *kept += find_oldest(s) != 0;
    return (judge_emptied(s, EMPTIED_STEPS, t));
}

/*
** Storage keeps an empty table for table_keep barriers. It frees the oldest
** one before that only if a new set finds no table. Thus a kept table makes
** no change fail, and a change fails only if each table has a row.
*/
bool rules_emptied(rules_try_t *t)
{
    static emptied_t s;
    static emptied_t mate;
    static uint32_t reached[4];
    static uint32_t kept;
    rules_rng_t r = { t->seed ^ 0x1f83d9abfb41bd6bull };
    const uint32_t tables = 2 + rules_below(&r, 5);
    const uint32_t keeps = rules_turn(t->seed) % 4 != 3 ? 1 + rules_below(&r, 4) : 100'000;
    const uint32_t tags = 2 * rules_below(&r, EMPTIED_SETS / 2);
    bool ok = open_emptied(&s, tables, keeps, tags)
        && open_emptied(&mate, tables, keeps, tags);

    if (!ok)
        (void)kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < EMPTIED_STEPS; i++) {
        const emptied_step_t p = draw_step(&s, &r);

        ok = write_sets(&s, &p) || kept_fail(t, "no write: %s",
            plan_heard.error);
        (void)follow(&s, &p);
        ok = ok && judge_emptied(&s, i, t) && (run_seer(&s, i, t)
            && judge_emptied(&s, i, t))
            && (i % 8 != 7 || follow_peer(&s, i, t))
            && (rules_below(&r, 3) || follow_mate(&s, &mate, t));
    }
    ok = ok && drop_seer(&s, &kept, t) && kept_chain(&r, t);
    plan_close(&mate.w);
    plan_close(&s.w);
    for (uint32_t i = 0; i < 4; i++)
        reached[i] += s.reached[i];
    rules_need("a kept table that takes a row again", reached[0]);
    rules_need("the oldest kept table that gives its place", reached[1]);
    rules_need("a change that finds no table", reached[2]);
    rules_need("a kept table that reaches its end", reached[3]);
    rules_need("a kept table that stays over an unload with no type", kept);
    return (ok);
}
