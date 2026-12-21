/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_bytes.h"
#include "storage_reach.h"
#include "storage_set.h"
#include "storage_sets.h"
#include "storage_view.h"

static bool is_shown(const storage_t *r, uint32_t t)
{
    const table_t *tab = &r->tables[t];

    return (t && t < r->table_high && (tab->rows || tab->kept) && !tab->set);
}

int storage_list_tables(const storage_t *r, bridge_table_row_t *out, int max)
{
    int count = 0;

    for (uint32_t t = 1; t < r->table_high; t++) {
        if (!is_shown(r, t))
            continue;
        if (out && count < max && r->tables[t].rows)
            out[count] = (bridge_table_row_t){ t, r->tables[t].rows,
                get_who(r, &r->tables[t]), 0, {} };
        else if (out && count < max)
            out[count] = (bridge_table_row_t){ .table = t, .kept = 1 };
        count++;
    }
    return (count);
}

int storage_table_types(const storage_t *r, uint32_t t, uint32_t *out,
    int max)
{
    const bridge_world_t *w = r->w;
    const storage_type_t *type;
    int count = 0;

    if (!is_shown(r, t))
        return (-1);
    for (uint32_t i = 0; i < w->listed_count; i++) {
        type = w->listed[i]->type;
        if (!set_has(get_set(r, t), type->id))
            continue;
        if (out && count < max)
            out[count] = i;
        count++;
    }
    return (count);
}

static int read_kept(const storage_t *r, const storage_type_t *type,
    bridge_column_t *out)
{
    if (type->size)
        out->base = r->w->shared + BRIDGE_EMPTY_COLUMN;
    if (type->kept == BRIDGE_TOGGLE)
        out->bits = (const uint64_t *)(const void *)r->w->shared;
    return (1);
}

int storage_read_column(const storage_t *r, uint32_t t,
    const storage_type_t *type, bridge_column_t *out)
{
    const table_t *tab = &r->tables[t];
    uint32_t column;

    if (!is_shown(r, t) || !set_has(get_set(r, t), type->id))
        return (0);
    column = get_columns(r, t)[type->id];
    *out = (bridge_column_t){ .stride = type->size, .rows = tab->rows };
    if (!tab->rows)
        return (read_kept(r, type, out));
    if (type->size)
        out->base = r->w->shared + column;
    if (type->kept == BRIDGE_TOGGLE)
        out->bits = (const uint64_t *)(const void *)(r->w->shared
            + get_bits(column, tab->room));
    return (1);
}
