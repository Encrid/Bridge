/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_KEEP_H
    #define BRIDGE_SRC_STORAGE_KEEP_H

    #include <string.h>

    #include "storage_reach.h"
    #include "storage_stamp.h"
    #include "storage_table.h"

    #if defined(BRIDGE_CUT_KEEP_BLOCK) && !defined(BRIDGE_TEST_BUILD)
        #error BRIDGE_CUT_* is for the test build of Bridge only
    #endif

    #ifdef BRIDGE_CUT_KEEP_BLOCK
constexpr bool KEEP_GIVES = false;
    #else
constexpr bool KEEP_GIVES = true;
    #endif

void storage_unkeep_table(storage_t *r, uint32_t t);

static inline void keep_table(storage_t *r, uint32_t t)
{
    table_t *tab = &r->tables[t];

    if (tab->block && KEEP_GIVES)
        block_column_free(r->w, r->w->shared + tab->block, tab->block_len);
    if (tab->block) {
        memset(get_columns(r, t), 0, 4u * r->type_room);
        forget_marks(r, t);
        touch(r, t, true);
    }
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
