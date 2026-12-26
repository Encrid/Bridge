/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_plan.h"
#include "rules_spoiled.h"

constexpr uint32_t TURNS = 7;
constexpr uint32_t SWAPS = 10;

static const char ME[] = "shape:shape@0.1.0";
static const char *const FILES[TURNS] = { "shapes", "shapes-1", "shapes-2",
    "shapes-3", "shapes-4", "shapes-5", "shapes-6" };

static void set(host_t *h)
{
    h->cfg.budget.direct_indexed = 8;
}

static bool load(rules_world_t *s, uint32_t turn)
{
    bridge_artifact_t a;

    host_state_guarded(&a, ME, FILES[turn]);
    a.cfg.spawns = 64;
    a.cfg.changes = 1 << 14;
    if (bridge_load(s->h.w, &a))
        return (false);
    rules_find_types(s);
    rules_frame(s);
    return (true);
}

/* The shape that the module gives to a type: tests/modules/shapes.c. */
static uint32_t shape_of(uint32_t i, uint32_t turn)
{
    return (i < 5 ? (i + turn) % 5 : 5 + (i + turn) % 2);
}

/* Gives a type of the module that the table has, or any if it has none. */
static uint32_t pick_type(rules_world_t *s, uint32_t table, uint32_t from,
    uint32_t *i)
{
    char name[] = "shape:T0";
    bridge_column_t c;
    uint32_t type = 0;

    for (uint32_t k = 0; k < TURNS; k++) {
        *i = (from + k) % TURNS;
        name[7] = (char)('0' + *i);
        type = plan_find_type(s->h.w, name);
        if (bridge_read_column(s->h.w, table, type, &c) == 1)
            break;
    }
    return (type);
}

/* Writes a value of 1 of the types of a table, which so keeps its rows. */
static void change_table(rules_world_t *s, rules_rng_t *r,
    const bridge_table_row_t *row, uint32_t turn)
{
    static const uint32_t SIZES[TURNS] = { 4, 8, 0, 4, 0, 4, 8 };
    const uint64_t value = rules_next(r);
    const uint32_t from = rules_below(r, TURNS);
    const uint64_t id = row->ids[rules_below(r, row->rows)];
    uint32_t i;
    const uint32_t type = pick_type(s, row->table, from, &i);
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, type, id,
        SIZES[shape_of(i, turn)] ? &value : nullptr };

    (void)bridge_write(s->h.w, ME, &e, 1);
}

/*
** Destroys the first entities of a table, mostly all of them. Storage keeps
** the empty table for some barriers.
*/
static void drain(rules_world_t *s, const bridge_table_row_t *row)
{
    bridge_edit_t e[8] = {};
    uint32_t n = 0;

    for (; n < row->rows && n < 8; n++)
        e[n] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, row->ids[n],
            nullptr };
    (void)bridge_write(s->h.w, ME, e, n);
}

/*
** Changes tables of the module, and entities of the world of the rules. The
** last change takes the rows of 2 tables away.
*/
static void change(rules_world_t *s, rules_rng_t *r, uint32_t turn)
{
    static bridge_table_row_t rows[REFUSED_TABLES];
    int n;
    uint32_t at;

    for (uint32_t k = 0; k < 12; k++) {
        n = bridge_list_tables(s->h.w, rows, REFUSED_TABLES);
        at = rules_below(r, n > 0 ? (uint32_t)n : 1);
        if (n > 0 && rows[at].rows)
            change_table(s, r, &rows[at], turn);
    }
    rules_step(s, r, false);
    rules_frame(s);
    for (uint32_t k = 0; k < 2; k++) {
        n = bridge_list_tables(s->h.w, rows, REFUSED_TABLES);
        at = rules_below(r, n > 0 ? (uint32_t)n : 1);
        if (n > 0 && rows[at].rows)
            drain(s, &rows[at]);
    }
}

/*
** The host reads the column of a type in each table, also in one that lost
** its rows. The column has a base when the type has bytes.
*/
static bool reads(rules_world_t *s, uint32_t type, bool tag, rules_try_t *t)
{
    static bridge_table_row_t rows[REFUSED_TABLES];
    int n = bridge_list_tables(s->h.w, rows, REFUSED_TABLES);
    bridge_column_t c;

    for (int i = 0; i < n; i++) {
        c = (bridge_column_t){};
        if (bridge_read_column(s->h.w, rows[i].table, type, &c) != 1
            || tag == (c.base == nullptr))
            continue;
        snprintf(t->why, sizeof(t->why), "the column of the type %u in the "
            "table %u, with %u rows", type, rows[i].table, rows[i].rows);
        return (false);
    }
    return (true);
}

static bool reads_each(rules_world_t *s, uint32_t turn, rules_try_t *t)
{
    char name[] = "shape:T0";
    uint32_t k;
    bool ok = true;

    for (uint32_t i = 0; ok && i < TURNS; i++) {
        name[7] = (char)('0' + i);
        k = shape_of(i, turn);
        ok = reads(s, plan_find_type(s->h.w, name), k == 2 || k == 4, t);
    }
    return (ok);
}

/* The image at since, and then the delta, give the image now. */
static bool follows(rules_world_t *s, rules_rng_t *r, uint32_t turn,
    rules_try_t *t)
{
    rules_bytes_t b[4] = { rules_take(s->h.w, -1) };
    uint32_t since = (uint32_t)bridge_read_tick(s->h.w);
    bool skip = t->flag && !strcmp(t->flag, "skip");
    bool ok;

    change(s, r, turn);
    b[1] = rules_take(s->h.w, since);
    b[2] = rules_take(s->h.w, -1);
    ok = rules_join(s, b[0], t) && (skip || rules_join(s, b[1], t));
    b[3] = rules_take(s->h.w, -1);
    ok = ok && rules_same(b[2], b[3], t, "after the delta");
    for (uint32_t i = 0; i < 4; i++)
        free(b[i].at);
    return (ok);
}

/*
** The marks of a delta belong to the types that the world had at that time.
** A module goes and another one comes, so a type takes the id of a type with
** another size or another storage. The delta after it still gives the image
** of the world: docs/extern/bridge.h.md, *bridge_take_delta*.
*/
bool rules_retyped(rules_try_t *t)
{
    static rules_world_t s;
    rules_rng_t r = { t->seed ^ 0x94d049bb133111ebull };
    uint32_t turn = (uint32_t)(t->seed % TURNS);
    bool ok = !rules_open_with(&s, t->seed, 8, set) && load(&s, turn);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    for (uint32_t i = 0; ok && i < SWAPS; i++) {
        ok = follows(&s, &r, turn, t) && reads_each(&s, turn, t);
        if (!ok)
            break;
        turn = (turn + 1u + rules_below(&r, TURNS - 1u)) % TURNS;
        ok = !bridge_unload(s.h.w, ME) && load(&s, turn);
        if (!ok)
            snprintf(t->why, sizeof(t->why), "the shapes of turn %u did not "
                "load: %.300s", turn, rules_last_say());
    }
    if (s.h.w)
        rules_close(&s, t);
    return (ok);
}
