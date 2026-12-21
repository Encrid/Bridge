/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"
#include "storage_bytes.h"
#include "storage_marks.h"
#include "storage_reach.h"
#include "storage_sets.h"
#include "storage_view.h"
#include "storage_walk.h"

static void put_column(const storage_t *r, uint32_t t, uint32_t id,
    image_out_t *o)
{
    const table_t *tab = &r->tables[t];
    const storage_type_t *type = r->types[id];
    uint32_t column = get_columns(r, t)[id];
    const uint8_t *shared = r->w->shared;

    if (type->kept == BRIDGE_TOGGLE)
        storage_image_bits(o, (const uint64_t *)(const void *)(shared
            + get_bits(column, tab->room)), 0, tab->rows);
    if (!type->size)
        return;
    image_put(o, shared + column, (uint64_t)type->size * tab->rows);
    image_put_zero(o, (8u - (uint64_t)type->size * tab->rows % 8u) % 8u);
}

static uint32_t count_columns(const storage_t *r, uint32_t t)
{
    walk_t walk = walk_set(get_set(r, t));
    uint32_t id = walk_next(r, &walk);
    uint32_t count = 0;

    while (id < r->type_room) {
        count++;
        id = walk_next(r, &walk);
    }
    return (count);
}

static void put_whole(const storage_t *r, uint32_t t, image_out_t *o)
{
    walk_t walk = walk_set(get_set(r, t));
    uint32_t id = walk_next(r, &walk);

    image_put_u32(o, t);
    image_put_u32(o, r->tables[t].rows);
    image_put_u32(o, count_columns(r, t));
    image_put_u32(o, 0);
    image_put(o, get_who(r, &r->tables[t]), 8ull * r->tables[t].rows);
    while (id < r->type_room) {
        image_put_u32(o, id);
        image_put_u32(o, 0);
        put_column(r, t, id, o);
        id = walk_next(r, &walk);
    }
}

static bool is_part(const storage_t *r, uint32_t t, const image_out_t *o)
{
    const row_mark_t *mark = o->delta && r->row_marks ? r->row_marks[t]
        : nullptr;

    return (mark && mark->rows == r->tables[t].rows
        && !is_since(mark->born, o->since));
}

void storage_image_rows(const storage_t *r, image_out_t *o)
{
    uint32_t count = 0;

    for (uint32_t t = 1; t < r->table_high; t++)
        count += r->tables[t].live && r->tables[t].rows;
    image_put_u32(o, count);
    image_put_u32(o, 0);
    for (uint32_t t = 1; t < r->table_high; t++) {
        if (!r->tables[t].live || !r->tables[t].rows)
            continue;
        if (is_part(r, t, o))
            storage_image_part(r, t, o);
        else
            put_whole(r, t, o);
    }
}
