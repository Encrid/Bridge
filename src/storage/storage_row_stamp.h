/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_ROW_STAMP_H
    #define BRIDGE_SRC_STORAGE_ROW_STAMP_H

    #include "bridge_cut.h"
    #include "storage_stamp.h"

constexpr uint32_t IMAGE_SETS = UINT32_MAX;

static inline uint32_t *get_row_stamp(const storage_t *r, uint32_t t)
{
    uint32_t slot = r->tables[t].set;

    return (slot ? get_stamp(r, 0, r->set_type[slot - 1]->id)
        : r->row_stamps + t);
}

static inline void stamp_rows(storage_t *r, uint32_t t)
{
    uint32_t *at[2];

    if (!r->row_stamps)
        return;
    at[0] = get_row_stamp(r, t);
    at[1] = r->row_stamps + t;
    *at[BRIDGE_CUT(changes_apart)] = r->w->ticks;
}

static inline void begin_stamps(const storage_t *r)
{
    for (uint32_t t = 0; r->row_stamps && t <= r->table_room; t++)
        r->row_stamps[t] = get_old_stamp(r);
    for (uint32_t id = 0; r->stamps && id < r->type_room; id++)
        *get_stamp(r, 0, id) = get_old_stamp(r);
}

#endif
