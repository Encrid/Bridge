/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept_handover.h"

static const char ME[] = "pa:one@0.1.0";

constexpr uint32_t CELLS_TYPES = 6;
constexpr uint32_t CELLS_ENTITIES = 12;

/* 1 type for each storage layout, in an order that the seed draws. */
typedef struct {
    plan_world_t w;
    uint32_t storage[CELLS_TYPES];
    uint32_t types[CELLS_TYPES];
    uint64_t ids[CELLS_ENTITIES];
    uint32_t value[CELLS_TYPES][CELLS_ENTITIES];
} cells_t;

static bool open_world(cells_t *s, rules_rng_t *r, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    const uint32_t turn = rules_below(r, CELLS_TYPES);
    char name[16];
    plan_t p = {};

    for (uint32_t k = 0; k < CELLS_TYPES; k++) {
        s->storage[k] = BRIDGE_TABLE + (k + turn) % CELLS_TYPES;
        plan_add(&p, "t 1 %u 4 4 pa:T%u { uint32_t v; }", s->storage[k], k);
    }
    s->w.wide = true;
    if (plan_open(&s->w) || plan_load(&s->w, &p, &m)
        || bridge_spawn(s->w.h.w, ME, s->ids, CELLS_ENTITIES))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    for (uint32_t k = 0; k < CELLS_TYPES; k++) {
        (void)snprintf(name, sizeof(name), "pa:T%u", k);
        s->types[k] = plan_find_type(s->w.h.w, name);
    }
    return (true);
}

/* Gives a value to an entity, or to the singleton. A message has neither. */
static bool give(cells_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t k = rules_below(r, CELLS_TYPES);
    const bool single = s->storage[k] == BRIDGE_SINGLETON;
    const uint32_t e = single ? 0 : rules_below(r, CELLS_ENTITIES);
    const uint32_t value = 1 + rules_below(r, 1000);
    const bridge_edit_t x = { BRIDGE_EDIT_ATTACH, s->types[k],
        single ? 0 : s->ids[e], &value };

    if (s->storage[k] == BRIDGE_MESSAGE)
        return (true);
    s->value[k][e] = value;
    return (!bridge_write(s->w.h.w, ME, &x, 1) || kept_fail(t, "a write was "
        "refused: %s", plan_heard.error));
}

/*
** The cells come in the order of the entities, each with its own value. With no
** room for them, the count is the same, and no cell is written.
*/
static bool judge(const cells_t *s, uint32_t k, rules_try_t *t)
{
    const bool none = s->storage[k] == BRIDGE_TABLE
        || s->storage[k] == BRIDGE_TOGGLE || s->storage[k] == BRIDGE_MESSAGE;
    const bool single = s->storage[k] == BRIDGE_SINGLETON;
    bridge_cell_t cells[CELLS_ENTITIES] = {};
    const int got = bridge_read_cells(s->w.h.w, s->types[k], cells,
        CELLS_ENTITIES);
    bridge_cell_t spare = { .id = 77 };
    int n = 0;

    if (bridge_read_cells(s->w.h.w, s->types[k], nullptr, 9) != got
        || bridge_read_cells(s->w.h.w, s->types[k], &spare, 0) != got
        || spare.id != 77)
        return (kept_fail(t, "storage %u gives another count with no room",
            s->storage[k]));
    for (uint32_t e = 0; !none && e < CELLS_ENTITIES; e++) {
        if (!s->value[k][e])
            continue;
        if (n >= got || cells[n].id != (single ? 0 : s->ids[e])
            || memcmp(cells[n].value, &s->value[k][e], sizeof(uint32_t)))
            return (kept_fail(t, "storage %u: cell %d of %d is not the one "
                "of entity %u", s->storage[k], n, got, e));
        n++;
    }
    return (got == (none ? -1 : n) || kept_fail(t, "storage %u gives %d "
        "cells, not %d", s->storage[k], got, none ? -1 : n));
}

/*
** Each value that storage keeps outside the tables has 1 cell, and a type of
** the tables or a message gives -1: *bridge_read_cells* in
** docs/extern/bridge.h.md.
*/
bool rules_cells(rules_try_t *t)
{
    static cells_t s;
    rules_rng_t r = { t->seed ^ 0x589965cc75374cc3ull };
    bool ok;

    s = (cells_t){};
    ok = open_world(&s, &r, t);
    for (uint32_t i = 0; ok && i < 32; i++)
        ok = give(&s, &r, t);
    for (uint32_t k = 0; ok && k < CELLS_TYPES; k++)
        ok = judge(&s, k, t);
    plan_close(&s.w);
    return (ok && rules_kept_parted(&r, t));
}
