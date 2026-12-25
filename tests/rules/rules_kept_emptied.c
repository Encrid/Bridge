/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

/*
** A world with few tables. In each step 1 entity takes another set of types,
** so 1 barrier fills 1 table at most, and empties 1 at most. The model holds
** the tables by their sets, as docs/extern/bridge.h.md, *The empty tables*,
** gives them. The table of a sparse set takes no id of the budget.
*/
constexpr uint32_t EMPTIED_TYPES = 6;
constexpr uint32_t EMPTIED_SPARSE = 2;
constexpr uint32_t EMPTIED_ENTITIES = 6;
constexpr uint32_t EMPTIED_STEPS = 64;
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
    uint32_t tables;
    uint32_t keeps;
} emptied_t;

static uint32_t reached[4];

static void set_emptied(host_t *h, void *ud)
{
    const emptied_t *s = ud;

    h->cfg.budget.tables = s->tables;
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

static bool open_emptied(emptied_t *s, rules_rng_t *r, bool ages)
{
    const plan_module_t me = { .identity = ME, .file = "planned",
        .failures = BRIDGE_NO_LIMIT };
    plan_t p = {};

    *s = (emptied_t){ .tables = 2 + rules_below(r, 5),
        .keeps = ages ? 1 + rules_below(r, 4) : 100'000 };
    s->w = (plan_world_t){ .wide = true, .set = set_emptied, .ud = s };
    for (uint32_t k = 0; k < EMPTIED_TYPES; k++)
        plan_add(&p, "t 1 %u 4 4 %s { uint32_t v; }", k < EMPTIED_TYPES
            - EMPTIED_SPARSE ? 1u : 2u, NAMES[k]);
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

/* Tells if the world has a table for the set, or room to make it. */
static bool take_table(emptied_t *s, uint32_t set)
{
    uint32_t count = 0;
    uint32_t old;

    if (!set || s->rows[set] || s->age[set]) {
        reached[0] += s->age[set] != 0;
        return (true);
    }
    for (uint32_t k = 1; k < EMPTIED_SETS; k++)
        count += s->rows[k] || s->age[k];
    old = find_oldest(s);
    if (count == s->tables && !old)
        return (false);
    if (count == s->tables) {
        s->age[old] = 0;
        reached[1]++;
    }
    return (true);
}

/* A barrier frees each table that is empty for as long as the world keeps it. */
static void end_ages(emptied_t *s)
{
    for (uint32_t k = 1; k < EMPTIED_SETS; k++) {
        reached[3] += s->age[k] > 1 && s->age[k] >= s->keeps;
        s->age[k] = s->age[k] >= s->keeps ? 0 : s->age[k];
    }
}

/* The barrier gives entity e the types of want, or leaves it as it was. */
static void follow(emptied_t *s, uint32_t e, uint32_t want)
{
    const uint32_t from = s->has[e] % EMPTIED_SETS;
    const uint32_t to = want % EMPTIED_SETS;
    const bool fits = from == to || take_table(s, to);

    reached[2] += !fits;
    for (uint32_t k = 1; k < EMPTIED_SETS; k++)
        s->age[k] += s->age[k] != 0;
    if (fits) {
        s->has[e] = want;
        s->rows[from] -= from != 0;
        s->rows[to] += to != 0;
        s->age[to] = 0;
        s->age[from] = from && !s->rows[from] ? 1 : 0;
    }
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
    for (uint32_t k = 1; k < EMPTIED_SETS; k++)
        s->age[k] += s->age[k] != 0;
    end_ages(s);
    return (seen == carriers || kept_fail(t, "step %u: a module sees %u "
        "entities with '%s', and there are %u", step, seen, NAMES[0],
        carriers));
}

static bool write_set(const emptied_t *s, uint32_t e, uint32_t want)
{
    static const uint32_t VALUE = 7;
    bridge_edit_t edits[EMPTIED_TYPES];
    const uint32_t other = s->has[e] ^ want;
    uint32_t n = 0;

    for (uint32_t k = 0; k < EMPTIED_TYPES; k++)
        if (other >> k & 1)
            edits[n++] = (bridge_edit_t){ want >> k & 1 ? BRIDGE_EDIT_ATTACH
                : BRIDGE_EDIT_DETACH, s->types[k], s->ids[e], &VALUE };
    return (!bridge_write(s->w.h.w, ME, edits, n));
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

/*
** Storage keeps an empty table for table_keep barriers. It frees the oldest
** one before that only if a new set finds no table. Thus a kept table makes
** no change fail, and a change fails only if each table has a row.
*/
bool rules_emptied(rules_try_t *t)
{
    static emptied_t s;
    rules_rng_t r = { t->seed ^ 0x1f83d9abfb41bd6bull };
    bool ok = open_emptied(&s, &r, t->seed % 4);

    if (!ok)
        (void)kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < EMPTIED_STEPS; i++) {
        const uint32_t e = rules_below(&r, EMPTIED_ENTITIES);
        const uint32_t want = rules_below(&r, 1u << EMPTIED_TYPES);

        if (want == s.has[e])
            continue;
        ok = write_set(&s, e, want) || kept_fail(t, "no write: %s",
            plan_heard.error);
        follow(&s, e, want);
        ok = ok && judge_emptied(&s, i, t) && (run_seer(&s, i, t)
            && judge_emptied(&s, i, t));
    }
    plan_close(&s.w);
    rules_need("a kept table that takes a row again", reached[0]);
    rules_need("the oldest kept table that gives its place", reached[1]);
    rules_need("a change that finds no table", reached[2]);
    rules_need("a kept table that reaches its end", reached[3]);
    return (ok);
}
