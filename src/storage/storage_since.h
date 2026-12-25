/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_SINCE_H
    #define BRIDGE_SRC_STORAGE_SINCE_H

    #include "storage_inside.h"

constexpr uint32_t STAMP_AGE = 1u << 30;
constexpr uint32_t AGE_STEP = 1u << 29;

static inline bool is_since(uint32_t stamp, uint32_t since)
{
    return ((int32_t)(stamp - since) >= 0);
}

static inline uint32_t get_old_stamp(const storage_t *r)
{
    return (r->w->ticks / AGE_STEP * AGE_STEP - STAMP_AGE);
}

#endif
