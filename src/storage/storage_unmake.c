/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_convert.h"
#include "storage_make.h"

static bool is_new(const storage_t *r, uint32_t t)
{
    const table_t *tab = &r->tables[t];

    return (tab->live && !tab->rows && !tab->kept);
}

static void free_first(storage_t *r, uint32_t t)
{
    uint32_t next;

    while (t && is_new(r, t)) {
        next = r->table_next[t];
        free_table(r, t);
        r->table_next[t] = next;
        t = next;
    }
}

static void clean_tables(storage_t *r, uint32_t dirty)
{
    table_t *tab;

    while (r->dirty_count > dirty) {
        r->dirty_count--;
        tab = &r->tables[r->dirty[r->dirty_count]];
        tab->touched = false;
        tab->reshaped = false;
    }
}

void storage_unmake_tables(storage_t *r, uint32_t high, uint32_t first,
    uint32_t dirty)
{
    bool again = false;

    high += (r->table_high - high) * (uint32_t)BRIDGE_CUT(new_tables);
    while (r->table_high > high) {
        r->table_high--;
        if (is_new(r, r->table_high))
            free_table(r, r->table_high);
    }
    free_first(r, first);
    r->table_free = first;
    for (uint32_t t = 1; t < r->table_high; t++) {
        if (!is_new(r, t))
            continue;
        free_table(r, t);
        again = true;
    }
    if (!again)
        clean_tables(r, dirty);
}
