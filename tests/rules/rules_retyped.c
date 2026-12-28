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
constexpr uint32_t TYPES = 8;
constexpr uint32_t SWAPS = 10;
constexpr uint32_t HELD_TYPES = 6;
constexpr uint32_t HELD = 5;

/*
** The sizes of the shapes, and the entities that the host keeps. There is a
** table and a toggle type of 16 bytes, and one of each of 4 bytes. So a type
** changes its kind and not its size if the turn moves by 2 or 4, or by 5 or 1.
*/
static const uint32_t SIZES[TYPES] = { 4, 16, 0, 16, 0, 4, 4, 8 };
static uint64_t held[HELD_TYPES][HELD];

static const char ME[] = "shape:shape@0.1.0";
static const char *const FILES[TURNS] = { "shapes", "shapes-1", "shapes-2",
    "shapes-3", "shapes-4", "shapes-5", "shapes-6" };

static void set(host_t *h)
{
    h->cfg.budget.direct_indexed = 8;
}

/* The shape that the module gives to a type: tests/modules/shapes.c. */
static uint32_t shape_of(uint32_t i, uint32_t turn)
{
    return (i < HELD_TYPES ? (i + turn) % HELD_TYPES
        : HELD_TYPES + (i + turn) % 2);
}

/*
** Entities of the host have a type each, and they lose it before the module
** goes. They get the type of the same name back at once, so a table has the
** same rows and the same ids of types, and another shape: no take comes between.
** Each 4th turn is the next one, so a type has another size and the same kind.
*/
static bool hold(rules_world_t *s, uint32_t turn, bool gives)
{
    static const uint32_t value[4] = { 1, 2, 3, 4 };
    char name[] = "shape:T0";
    bridge_edit_t e = { gives ? BRIDGE_EDIT_ATTACH : BRIDGE_EDIT_DETACH };
    int got = 0;

    for (uint32_t i = 0; i < HELD_TYPES * HELD && got != 1; i++) {
        uint64_t *id = &held[i / HELD][i % HELD];

        name[7] = (char)('0' + i / HELD);
        e.type = plan_find_type(s->h.w, name);
        e.id = *id;
        e.value = gives && SIZES[shape_of(i / HELD, turn)] ? value : nullptr;
        got = *id ? bridge_write(s->h.w, ME, &e, 1) : BRIDGE_WRITE_SKIPPED;
        if (!gives || got != BRIDGE_WRITE_SKIPPED)
            continue;
        got = bridge_spawn(s->h.w, ME, id, 1);
        e.id = *id;
        got = got ? 1 : bridge_write(s->h.w, ME, &e, 1);
    }
    return (got != 1);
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
    if (!hold(s, turn, true))
        return (false);
    rules_frame(s);
    return (true);
}

/* Gives a type of the module that the table has, or any if it has none. */
static uint32_t pick_type(rules_world_t *s, uint32_t table, uint32_t from,
    uint32_t *i)
{
    char name[] = "shape:T0";
    bridge_column_t c;
    uint32_t type = 0;

    for (uint32_t k = 0; k < TYPES; k++) {
        *i = (from + k) % TYPES;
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
    const uint64_t value[2] = { rules_next(r), rules_next(r) };
    const uint32_t from = rules_below(r, TYPES);
    const uint64_t id = row->ids[rules_below(r, row->rows)];
    uint32_t i;
    const uint32_t type = pick_type(s, row->table, from, &i);
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, type, id,
        SIZES[shape_of(i, turn)] ? value : nullptr };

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
** An entity of each table of the host goes, and another one comes in its place.
** So the table has as many rows as at the take before, and other entities.
*/
static void replace(rules_world_t *s, uint32_t turn)
{
    static const uint32_t value[4] = { 5, 6, 7, 8 };
    char name[] = "shape:T0";
    bridge_edit_t e[2] = { { .kind = BRIDGE_EDIT_DESTROY },
        { .kind = BRIDGE_EDIT_ATTACH } };

    for (uint32_t i = 0; i < HELD_TYPES; i++) {
        name[7] = (char)('0' + i);
        e[0].id = held[i][0];
        e[1].type = plan_find_type(s->h.w, name);
        e[1].value = SIZES[shape_of(i, turn)] ? value : nullptr;
        if (!bridge_spawn(s->h.w, ME, &e[1].id, 1)
            && bridge_write(s->h.w, ME, e, 2) != 1)
            held[i][0] = e[1].id;
    }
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
    replace(s, turn);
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

    for (uint32_t i = 0; ok && i < TYPES; i++) {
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
    bool ok;

    memset(held, 0, sizeof(held));
    ok = !rules_open_with(&s, t->seed, 8, set) && load(&s, turn);

    if (!ok)
        snprintf(t->why, sizeof(t->why), "no world: %s", rules_last_say());
    for (uint32_t i = 0; ok && i < SWAPS; i++) {
        ok = follows(&s, &r, turn, t) && reads_each(&s, turn, t);
        if (!ok)
            break;
        turn = (turn + 1u + (i % 4 == 1 ? 0 : rules_below(&r, TURNS - 1u)))
            % TURNS;
        ok = hold(&s, turn, false) && !bridge_unload(s.h.w, ME)
            && load(&s, turn);
        if (!ok)
            snprintf(t->why, sizeof(t->why), "the shapes of turn %u did not "
                "load: %.300s", turn, rules_last_say());
    }
    if (s.h.w)
        rules_close(&s, t);
    return (ok);
}
