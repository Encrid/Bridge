/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_claim.h"
#include "storage.h"
#include "storage_grow.h"
#include "storage_named.h"
#include "storage_read.h"
#include "storage_row.h"

static void rebuild_table(storage_t *r, uint32_t t)
{
    table_t *tab = &r->tables[t];
    uint32_t slot = find_set_slot(r, get_set(r, t));

    tab->set = slot < r->set_room ? slot + 1u : 0;
    r->table_count += !tab->set;
    if (tab->set)
        r->set_table[slot] = t;
    if (tab->named)
        name_table(r, t);
    if (!tab->room)
        return;
    tab->block_len = (uint32_t)lay_out(r, get_set(r, t), tab->room);
    place_columns(r, t);
}

static void seat_rows(storage_t *r, uint32_t t)
{
    const table_t *tab = &r->tables[t];
    const uint64_t *who = get_who(r, tab);

    for (uint32_t row = 0; row < tab->rows; row++)
        seat_row(r, tab, (uint32_t)who[row], row);
}

static void rebuild_tables(storage_t *r)
{
    size_t cells = 4u * (size_t)r->set_room * r->w->entities;

    memset(r->hash, 0, 4u * (size_t)r->hash_room);
    memset(r->set_table, 0, 4u * (size_t)r->set_room);
    memset(r->where, 0, cells);
    memset(r->w->shared + r->w->sparse, 0, cells);
    r->table_count = 0;
    for (uint32_t t = 1; t < r->table_high; t++)
        if (r->tables[t].live)
            rebuild_table(r, t);
    for (uint32_t t = 1; t < r->table_high; t++)
        if (r->tables[t].live && r->tables[t].set)
            seat_rows(r, t);
}

void storage_rebuild(storage_t *r)
{
    BRIDGE_CLAIM(!(r->dirty_count | r->doomed_count));
    rebuild_tables(r);
    storage_rebuild_index(r);
    storage_rebuild_terms(r);
    storage_rebuild_directory(r);
}
