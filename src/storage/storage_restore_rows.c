/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_layout.h"
#include "storage_read.h"

static bool is_column_type(const storage_t *r, uint32_t id)
{
    const storage_type_t *type = id < r->type_room ? r->types[id] : nullptr;

    return (type && (type->kept == BRIDGE_TABLE
        || type->kept == BRIDGE_TOGGLE || type->kept == BRIDGE_SPARSE_SET));
}

static void read_column(storage_t *r, image_in_t *in, const table_t *tab,
    uint32_t want)
{
    uint32_t id = image_u32(in);
    const storage_type_t *type;
    uint32_t column;
    uint64_t len;

    image_pad(in, 4);
    if (!image_check(in, is_column_type(r, id) && (!in->write
        || id == want), "a column is not a type of its table"))
        return;
    type = r->types[id];
    column = tab->block + (uint32_t)r->at[id];
    if (type->kept == BRIDGE_TOGGLE)
        image_bits(in, in->write ? (uint64_t *)(void *)(r->w->shared
            + get_bits(column, tab->room)) : r->scratch, tab->rows);
    len = (uint64_t)type->size * tab->rows;
    image_get(in, r->w->shared + column, len);
    image_pad(in, (8u - len % 8u) % 8u);
}

static bool is_rows_fit(const storage_t *r, const image_in_t *in, uint32_t t,
    const uint32_t *v)
{
    uint32_t count = 0;

    if (!t || t > r->table_room || !v[0] || v[0] > r->w->entities
        || v[1] > r->type_room)
        return (false);
    if (!in->write)
        return (true);
    for (uint32_t i = 0; i < r->words; i++)
        count += (uint32_t)__builtin_popcountll(get_set(r, t)[i]);
    return (t > in->last && t < r->table_high && r->tables[t].live
        && r->tables[t].rows == v[0] && count == v[1]);
}

static void read_rows(storage_t *r, image_in_t *in)
{
    uint32_t t = image_u32(in);
    uint32_t v[2] = { image_u32(in), 0 };
    table_t tab = { .rows = v[0] };
    walk_t walk = walk_set(r->scratch);

    v[1] = image_u32(in);
    image_pad(in, 4);
    if (!image_check(in, is_rows_fit(r, in, t, v), "a table of the rows "
        "differs from its table"))
        return;
    in->last = t;
    if (in->write) {
        tab = r->tables[t];
        walk = walk_set(get_set(r, t));
        (void)lay_out(r, get_set(r, t), tab.room);
    }
    storage_restore_who(r, in, &tab, v[0]);
    for (uint32_t i = 0; i < v[1] && !in->why; i++)
        read_column(r, in, &tab, walk_next(r, &walk));
}

void storage_restore_rows(storage_t *r, image_in_t *in)
{
    uint32_t count = image_u32(in);
    uint32_t live = 0;

    image_pad(in, 4);
    in->last = 0;
    for (uint32_t i = 0; i < count && !in->why; i++)
        read_rows(r, in);
    for (uint32_t t = 1; in->write && t < r->table_high; t++)
        live += r->tables[t].live && r->tables[t].rows;
    (void)image_check(in, !in->write || live == count, "the rows leave out "
        "a table with rows");
}
