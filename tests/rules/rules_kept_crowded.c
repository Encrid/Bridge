/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_spoiled.h"

/*
** Each table that [budget] tables allows is in use, and a sparse set has a
** table of its own. An image says that this table holds a type of the tables,
** so it has 1 table too many, and the sparse set would find no id for one. It
** is refused, and the world stays: *An image refused* in
** docs/extern/bridge.h.md.
*/
constexpr uint32_t CROWDED_MOST = 6;
constexpr uint32_t CROWDED_RECORD = 9;
constexpr uint32_t CROWDED_NAMED = 2;
constexpr uint32_t CROWDED_WORDS = 8;

static const char ME[] = "pa:one@0.1.0";

typedef struct {
    plan_world_t w;
    uint32_t tables;
    uint32_t sets;
    uint64_t ids[CROWDED_MOST + 1];
} crowded_t;

static void set_tables(host_t *h, void *ud)
{
    const crowded_t *s = ud;

    h->cfg.budget.tables = s->tables;
    h->cfg.budget.sparse_sets = s->sets;
}

static bool attach(crowded_t *s, uint32_t type, uint64_t id)
{
    char name[] = "pa:T0";
    bridge_edit_t e;

    name[4] = (char)('0' + type);
    e = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w, name),
        id, nullptr };
    return (!bridge_write(s->w.h.w, ME, &e, 1));
}

/* The types T0 to Tn are in tables, 1 more than the budget, and Tn+1 is not. */
static bool open_world(crowded_t *s, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    plan_t p = {};
    bool ok;

    s->w = (plan_world_t){ .wide = true, .set = set_tables, .ud = s };
    for (uint32_t k = 0; k <= s->tables + s->sets; k++)
        plan_add(&p, "t %u %u 0 1 pa:T%u ", (uint32_t)BRIDGE_TAG,
            (uint32_t)(k <= s->tables ? BRIDGE_TABLE : BRIDGE_SPARSE_SET), k);
    ok = !plan_open(&s->w) && !plan_load(&s->w, &p, &m)
        && !bridge_spawn(s->w.h.w, ME, s->ids, s->tables + 1);
    for (uint32_t k = 0; ok && k < s->tables; k++)
        ok = attach(s, k, s->ids[k]);
    return ((ok && attach(s, s->tables + 1, s->ids[s->tables]))
        || kept_fail(t, "no world: %s", plan_heard.error));
}

/*
** The table at this place holds this type, and its 1 row too. A table of 1 tag
** and 1 row is 8 words of the rows, and the type is the word 6 of them.
*/
static void retype(const crowded_t *s, rules_bytes_t b, uint32_t at,
    uint32_t *table, uint32_t type)
{
    uint64_t len;
    uint32_t *entry = spoil_body(b, 2, &len) + 2
        + 3ull * (uint32_t)s->ids[s->tables];
    uint32_t *rows = spoil_body(b, 4, &len);

    table[0] |= CROWDED_NAMED;
    memset(table + CROWDED_RECORD, 0, 4 * CROWDED_WORDS);
    table[CROWDED_RECORD + type / 32] = 1u << type % 32;
    entry[0] = at + 1;
    entry[1] = 0;
    for (uint32_t i = 0; i < rows[0]; i++)
        if (rows[2 + 8 * i] == at + 1)
            rows[2 + 8 * i + 6] = type;
}

/* The first type of a table, or the count of the types. */
static uint32_t get_type(const uint32_t *set)
{
    uint32_t type = 0;

    while (type < 32 * CROWDED_WORDS && !(set[type / 32] >> type % 32 & 1))
        type++;
    return (type);
}

/* Gives the table of the sparse set the 1 type that no table holds. */
static bool forge(const crowded_t *s, rules_bytes_t b)
{
    static uint64_t spots[SPOIL_SPOTS];
    static spoil_kinds_t kinds;
    uint64_t len;
    uint32_t *tables = spoil_body(b, SPOIL_TABLES, &len);
    uint32_t count = 0;
    bool held[32 * CROWDED_WORDS + 1] = {};
    uint32_t at = UINT32_MAX;

    (void)spoil_tables((uint8_t *)tables, len, spots, &count);
    spoil_read_kinds(b, &kinds);
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t type = get_type(tables + spots[i] / 4u
            + CROWDED_RECORD);

        held[type] = true;
        if (type < SPOIL_IDS && kinds.kept[type] == BRIDGE_SPARSE_SET)
            at = i;
    }
    for (uint32_t type = 0; at < count && type < SPOIL_IDS; type++)
        if (kinds.kept[type] == BRIDGE_TABLE && !held[type]) {
            retype(s, b, at, tables + spots[at] / 4u, type);
            return (true);
        }
    return (false);
}

bool rules_crowded(rules_try_t *t)
{
    static crowded_t s;
    rules_rng_t r = { t->seed ^ 0x9b05688c2b3e6c1full };
    rules_bytes_t was;
    rules_bytes_t bad;
    rules_bytes_t now;
    bool ok;

    plan_room.leaves = true;
    s = (crowded_t){ .tables = 1 + rules_below(&r, CROWDED_MOST - 1),
        .sets = 1 + rules_below(&r, 3) };
    if (!open_world(&s, t))
        return (false);
    was = rules_take(s.w.h.w, -1);
    bad = rules_take(s.w.h.w, -1);
    ok = !bridge_apply_image(s.w.h.w, was.at, (uint64_t)was.len)
        || kept_fail(t, "the good image: %s", plan_heard.error);
    ok = ok && (forge(&s, bad) || kept_fail(t, "no table to forge"));
    plan_forget();
    if (ok && (!bridge_apply_image(s.w.h.w, bad.at, (uint64_t)bad.len)
        || !plan_said("its tables are more than [budget] tables")))
        ok = kept_fail(t, "%u tables with a budget of %u: \"%s\"",
            s.tables + 1, s.tables, plan_heard.error);
    now = rules_take(s.w.h.w, -1);
    ok = ok && rules_same(was, now, t, "the world after a refusal");
    ok = ok && attach(&s, s.tables + 1, s.ids[0])
        && !bridge_run_phase(s.w.h.w, "update");
    free(was.at);
    free(bad.at);
    free(now.at);
    plan_close(&s.w);
    return (ok);
}
