/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_PAGE_H
    #define BRIDGE_SRC_STORAGE_PAGE_H

    #include "storage_inside.h"

constexpr uint32_t STAMP_PAGE = 64;

static inline bool is_since(uint32_t stamp, uint32_t since)
{
    return ((int32_t)(stamp - since) >= 0);
}

static inline void stamp_page(storage_t *r, uint32_t index)
{
    if (r->page_stamps)
        r->page_stamps[index / STAMP_PAGE] = r->w->ticks;
}

static inline void stamp_ref(const storage_t *r, uint32_t slot,
    uint64_t entity)
{
    if (!r->ref_stamps)
        return;
    r->ref_stamps[slot] = r->w->ticks;
    r->head_stamps[(uint32_t)entity / STAMP_PAGE] = r->w->ticks;
}

static inline void stamp_cells(const storage_t *r, uint32_t id,
    uint32_t kind)
{
    if (r->cell_stamps)
        r->cell_stamps[2u * id + kind] = r->w->ticks;
}

static inline void stamp_items(const storage_t *r, uint32_t id,
    uint32_t number)
{
    if (r->item_stamps) {
        r->item_stamps[id] = number;
        r->item_stamps[r->type_room] = number;
    }
}

#endif
