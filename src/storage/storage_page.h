/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_PAGE_H
    #define BRIDGE_SRC_STORAGE_PAGE_H

    #include "storage_inside.h"

constexpr uint32_t STAMP_PAGE = 1024;

static inline bool is_since(uint32_t stamp, uint32_t since)
{
    return ((int32_t)(stamp - since) >= 0);
}

static inline void stamp_page(storage_t *r, uint32_t index)
{
    if (r->page_stamps)
        r->page_stamps[index / STAMP_PAGE] = r->w->ticks;
}

#endif
