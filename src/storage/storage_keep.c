/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_forget.h"

void storage_unkeep_table(storage_t *r, uint32_t t)
{
    table_t *tab = &r->tables[t];

    if (!tab->kept)
        return;
    if (tab->keep_prev)
        r->tables[tab->keep_prev].keep_next = tab->keep_next;
    else
        r->keep_head = tab->keep_next;
    if (tab->keep_next)
        r->tables[tab->keep_next].keep_prev = tab->keep_prev;
    else
        r->keep_tail = tab->keep_prev;
    tab->kept = false;
    tab->keep_prev = 0;
    tab->keep_next = 0;
}

void storage_free_empty(storage_t *r)
{
    free_kept(r, !BRIDGE_CUT(kept_table));
}
