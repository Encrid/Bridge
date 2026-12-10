/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_KEEP_H
    #define BRIDGE_SRC_STORAGE_KEEP_H

    #include <string.h>

    #include "storage_reach.h"
    #include "storage_table.h"

static inline void unkeep_table(storage_t *r, uint32_t t)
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

static inline void keep_table(storage_t *r, uint32_t t)
{
    table_t *tab = &r->tables[t];

    if (tab->block) {
        block_column_free(r->w, r->w->shared + tab->block, tab->block_len);
        memset(get_columns(r, t), 0, 4u * r->type_room);
        touch(r, t, true);
    }
    if (tab->block && r->col_hash)
        memset(r->col_hash + (size_t)t * r->type_room, 0, 8u * r->type_room);
    tab->room = 0;
    tab->block = 0;
    tab->block_len = 0;
    tab->kept = true;
    tab->emptied = r->w->barriers;
    tab->keep_prev = r->keep_tail;
    if (r->keep_tail)
        r->tables[r->keep_tail].keep_next = t;
    else
        r->keep_head = t;
    r->keep_tail = t;
}

static inline bool is_aged(const storage_t *r, uint32_t t)
{
    return (r->w->barriers - r->tables[t].emptied + 1u >= r->w->table_keep);
}

static inline uint32_t find_oldest_kept(const storage_t *r)
{
    uint32_t t = r->keep_head;

    while (t && r->tables[t].set)
        t = r->tables[t].keep_next;
    return (t);
}

#endif
