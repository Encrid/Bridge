/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_reach.h"
#include "storage_set.h"
#include "storage_sets.h"
#include "storage_view.h"

static uint32_t count_off_rows(storage_t *r, uint32_t t,
    const storage_type_t *type)
{
    const table_t *tab = &r->tables[t];
    uint32_t column = get_columns(r, t)[type->id];
    uint32_t n = 0;
    uint32_t row = 0;

    while (row < tab->rows) {
        n += !is_on(r, column, tab->room, row);
        row++;
    }
    return (n);
}

uint32_t storage_count_off(storage_t *r, const storage_type_t *type)
{
    uint32_t n = 0;
    uint32_t t = 1;

    while (type->kept == BRIDGE_TOGGLE && t < r->table_high) {
        if (r->tables[t].live && set_has(get_set(r, t), type->id))
            n += count_off_rows(r, t, type);
        t++;
    }
    return (n);
}
