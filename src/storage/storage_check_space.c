/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "storage.h"
#include "storage_read.h"

static int by_at(const void *a, const void *b)
{
    const range_t *x = a;
    const range_t *y = b;

    if (x->at == y->at)
        return ((x->len > y->len) - (x->len < y->len));
    return (x->at > y->at ? 1 : -1);
}

uint64_t storage_check_apart(range_t *list, uint32_t count, uint32_t used)
{
    uint64_t end = 0;
    uint64_t sum = 0;

    qsort(list, count, sizeof(*list), by_at);
    for (uint32_t i = 0; i < count; i++) {
        if (list[i].at < end)
            return (SPACE_OVERLAPS);
        end = (uint64_t)list[i].at + list[i].len;
        sum += list[i].len;
    }
    return (end <= used ? used - sum : SPACE_OVERLAPS);
}

static uint32_t add_place(range_t *list, uint32_t count, uint64_t at,
    uint64_t len)
{
    if (!len)
        return (count);
    list[count] = (range_t){ (uint32_t)at, (uint32_t)((len + 15u) & ~15ull) };
    return (count + 1u);
}

static uint32_t add_columns(const storage_t *r, range_t *list)
{
    const bridge_world_t *w = r->w;
    const storage_type_t *type;
    uint32_t count = w->column_space.count;

    memcpy(list, w->column_space.gaps, count * sizeof(*list));
    for (uint32_t t = 1; t < r->table_high; t++)
        if (r->tables[t].live)
            count = add_place(list, count, r->tables[t].block - w->columns,
                r->tables[t].block_len);
    for (uint32_t id = 0; id < r->type_room; id++) {
        type = r->types[id];
        if (!type)
            continue;
        count = add_place(list, count, type->cells - w->columns,
            type->cells_len);
        count = add_place(list, count, type->list_record - w->columns,
            type->list_len);
    }
    return (count);
}

uint64_t storage_check_columns(const storage_t *r, range_t *list)
{
    return (storage_check_apart(list, add_columns(r, list),
        r->w->column_space.used));
}
