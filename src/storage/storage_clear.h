/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_CLEAR_H
    #define BRIDGE_SRC_STORAGE_CLEAR_H

    #include <string.h>

    #include "bridge_claim.h"
    #include "bridge_cut.h"
    #include "storage_reach.h"
    #include "storage_row_stamp.h"

static inline void clear_table(storage_t *r, uint32_t t)
{
    r->tables[t] = (table_t){};
    r->table_next[t] = 0;
    memset(r->sets + (size_t)t * r->words, 0, 8u * r->words);
    memset(r->columns + (size_t)t * r->type_room, 0, 4u * r->type_room);
    forget_marks(r, t);
    if (r->row_stamps)
        r->row_stamps[t] = get_old_stamp(r);
}

static inline void clear_rest(storage_t *r, uint32_t from, uint32_t end)
{
    for (uint32_t t = from + BRIDGE_CUT(tables_left); t < end; t++)
        clear_table(r, t);
    if (from < end)
        BRIDGE_CLAIM(!r->tables[from].live);
    for (uint32_t t = end; r->row_stamps && t <= r->table_room; t++)
        r->row_stamps[t] = get_old_stamp(r);
}

#endif
