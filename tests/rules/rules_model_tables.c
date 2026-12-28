/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_model.h"

static bool in_table(const model_t *m, uint32_t k)
{
    return (m->types[k].storage == BRIDGE_TABLE
        || m->types[k].storage == BRIDGE_TOGGLE);
}

/* The types that the table of an entity holds, by their place in the plan. */
uint32_t model_get_set(const model_t *m, uint32_t e)
{
    uint32_t set = 0;

    for (uint32_t k = 0; k < m->type_count; k++)
        if (in_table(m, k))
            set |= m->now[e].has & 1u << k;
    return (set);
}

/* The turn of the entity of an id of the world, or UINT32_MAX. */
uint32_t model_get_turn(const model_t *m, uint64_t id)
{
    for (uint32_t e = 1; e < m->count; e++)
        if (m->made[e] == id && m->now[e].state != MODEL_DEAD)
            return (e);
    return (UINT32_MAX);
}

/* Tells if bytes of the world are the value of an entity, but its lists. */
bool model_is_value(const model_t *m, uint32_t e, uint32_t k, const void *at)
{
    const played_layout_t *l = m->types[k].l;
    const uint8_t *is = at;
    const uint32_t from = l->list ? l->list - 1u : 0;
    const uint32_t to = l->list ? from + (uint32_t)sizeof(bridge_items_t)
        + (uint32_t)l->room * l->item : 0;

    for (uint32_t i = 0; i < l->size; i++)
        if ((i < from || i >= to) && is[i] != m->now[e].v[k].bytes[i])
            return (false);
    return (true);
}

/*
** A kept table has no columns: the bits are the first 8 bytes of the shared
** memory, which stay 0, and the values are at BRIDGE_EMPTY_COLUMN from them.
*/
static bool is_empty(const bridge_column_t *c)
{
    const uint8_t *at = (const uint8_t *)c->bits;

    return (!at || (!c->bits[0]
        && (!c->base || at + BRIDGE_EMPTY_COLUMN == c->base)));
}

static bool judge_column(const model_t *m, const bridge_table_row_t *row,
    uint32_t k, rules_try_t *t)
{
    const bool toggle = m->types[k].storage == BRIDGE_TOGGLE;
    bridge_column_t c = {};
    uint32_t e;

    if (bridge_read_column(m->w.h.w, row->table, m->types[k].type, &c) != 1
        || c.rows != row->rows || c.stride != m->types[k].l->size
        || (c.bits != nullptr) != toggle || (c.base != nullptr)
        != (c.stride != 0))
        return (kept_fail(t, "table %u: the column of type %u has %u rows "
            "of %u bytes", row->table, k, c.rows, c.stride));
    if (!row->rows && !is_empty(&c))
        return (kept_fail(t, "table %u: the column of type %u is not the "
            "empty one", row->table, k));
    for (uint32_t i = 0; i < row->rows; i++) {
        e = model_get_turn(m, row->ids[i]);
        if ((c.stride && !model_is_value(m, e, k, (const uint8_t *)c.base
            + (size_t)i * c.stride)) || (toggle && (c.bits[i / 64]
            >> i % 64 & 1) != m->now[e].v[k].on))
            return (kept_fail(t, "table %u: row %u of type %u is not the "
                "value of entity %u", row->table, i, k, e));
    }
    return (true);
}

/* A table gives no column of a type that it does not hold. */
static bool judge_none(const model_t *m, const bridge_table_row_t *row,
    uint32_t k, rules_try_t *t)
{
    bridge_column_t c = {};

    return (!bridge_read_column(m->w.h.w, row->table, m->types[k].type, &c)
        || kept_fail(t, "table %u gives a column of type %u, which it does "
            "not hold", row->table, k));
}

/* Each row is an entity that holds just the types of the table. */
static bool judge_rows(const model_t *m, const bridge_table_row_t *row,
    uint32_t set, rules_try_t *t)
{
    uint32_t e;
    bool ok = true;

    for (uint32_t i = 0; i < row->rows; i++) {
        e = model_get_turn(m, row->ids[i]);
        if (e == UINT32_MAX || model_get_set(m, e) != set)
            return (kept_fail(t, "table %u of the types %x: row %u is entity "
                "%u", row->table, set, i, e));
    }
    for (uint32_t k = 0; ok && k < m->type_count; k++)
        ok = set >> k & 1 ? judge_column(m, row, k, t)
            : judge_none(m, row, k, t);
    return (ok);
}

/*
** The set of a table, as the places of its types in the plan. With less room,
** or none, the count stays the same and nothing lies past the room.
*/
static uint32_t read_set(const model_t *m, uint32_t table)
{
    uint32_t types[2 * MODEL_TYPES];
    const int n = bridge_table_types(m->w.h.w, table, types,
        2 * MODEL_TYPES);
    const uint32_t mark = UINT32_MAX - 1;
    uint32_t few[2] = { mark, mark };
    uint32_t set = 0;

    if (bridge_table_types(m->w.h.w, table, few, 1) != n || few[1] != mark
        || bridge_table_types(m->w.h.w, table, nullptr, 1) != n)
        return (UINT32_MAX);
    for (int i = 0; i < n && i < (int)(2 * MODEL_TYPES); i++)
        for (uint32_t k = 0; k < m->type_count; k++)
            set |= (uint32_t)(m->types[k].type == types[i]) << k;
    return (n == __builtin_popcount(set) ? set : UINT32_MAX);
}

/*
** The tables hold each entity with a type of a table 1 time, and each set of
** types has 1 table.
*/
bool model_judge_tables(const model_t *m, rules_try_t *t)
{
    static bridge_table_row_t rows[MODEL_TABLES];
    static uint32_t sets[MODEL_TABLES];
    const int n = bridge_list_tables(m->w.h.w, rows, MODEL_TABLES);
    uint32_t left = 0;
    bool ok = n >= 0 && n <= (int)MODEL_TABLES;

    for (uint32_t e = 1; e < m->count; e++)
        left += m->now[e].state != MODEL_DEAD && model_get_set(m, e);
    for (int i = 0; ok && i < n; i++) {
        sets[i] = read_set(m, rows[i].table);
        left -= rows[i].rows;
        ok = sets[i] && (rows[i].kept == !rows[i].rows)
            && (!i || rows[i].table > rows[i - 1].table);
        for (int o = 0; ok && o < i; o++)
            ok = sets[o] != sets[i];
        if (!ok)
            return (kept_fail(t, "table %u of the types %x, with %u rows, is "
                "wrong in the list", rows[i].table, sets[i], rows[i].rows));
        ok = judge_rows(m, &rows[i], sets[i], t);
    }
    return (ok && (!left || kept_fail(t, "the tables have %d rows too few",
        (int)left)));
}
