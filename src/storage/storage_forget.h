/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_FORGET_H
    #define BRIDGE_SRC_STORAGE_FORGET_H

    #include "bridge_cut.h"
    #include "storage_make.h"

static inline void unsize_table(storage_t *r, uint32_t t)
{
    r->tables[t].incoming = 0;
    r->tables[t].sized = false;
}

static inline void forget_changed(storage_t *r)
{
    uint32_t index;
    uint32_t i = 0;

    while (i < r->changed_count) {
        index = r->changed[i];
        if (r->dest[index])
            unsize_table(r, r->dest[index]);
        r->folded[index] = 0;
        i++;
    }
    r->changed_count = 0;
}

static inline void forget_sets(storage_t *r)
{
    uint32_t slot = 0;

    while (slot < r->set_room) {
        if (r->set_table[slot])
            unsize_table(r, r->set_table[slot]);
        slot++;
    }
}

static inline void free_kept(storage_t *r, bool all)
{
    while (r->keep_head && (all || is_aged(r, r->keep_head)))
        free_table(r, r->keep_head);
}

static inline void forget_all(storage_t *r)
{
    const table_t *tab;

    forget_changed(r);
    forget_sets(r);
    for (uint32_t i = 0; i < r->dirty_count; i++) {
        tab = &r->tables[r->dirty[i]];
        if (!tab->live || tab->rows)
            continue;
        if (!BRIDGE_CUT(kept_twice))
            storage_unkeep_table(r, r->dirty[i]);
        if (tab->named)
            keep_table(r, r->dirty[i]);
        else
            free_table(r, r->dirty[i]);
    }
    free_kept(r, false);
}

#endif
