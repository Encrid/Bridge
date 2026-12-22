/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_STAMP_H
    #define BRIDGE_SRC_STORAGE_STAMP_H

    #include <string.h>

    #include "storage_inside.h"
    #include "storage_page.h"

static inline uint32_t *get_stamp(const storage_t *r, uint32_t t, uint32_t id)
{
    return (r->stamps + (size_t)t * r->type_room + id);
}

static inline void forget_marks(storage_t *r, uint32_t t)
{
    if (r->col_hash)
        memset(r->col_hash + (size_t)t * r->type_room, 0, 8u * r->type_room);
    if (r->stamps) {
        memset(r->stamps + (size_t)t * r->type_room, 0, 4u * r->type_room);
        r->row_stamps[t] = 0;
    }
}

static inline void stamp_column(storage_t *r, uint32_t t, uint32_t id,
    uint32_t number)
{
    if (r->stamps)
        *get_stamp(r, t, id) = number;
}

static inline void stamp_type(storage_t *r, uint32_t t,
    const storage_type_t *type, uint32_t number)
{
    if (type->kept == BRIDGE_SPARSE_SET)
        t = r->set_table[type->slot];
    if (type->kept <= BRIDGE_TOGGLE)
        stamp_column(r, t, type->id, number);
    if (type->kept == BRIDGE_DIRECT_INDEXED && r->cell_stamps)
        r->cell_stamps[2u * type->id] = number;
    if (type->list_count && r->item_stamps) {
        r->item_stamps[type->id] = number;
        r->item_stamps[r->type_room] = number;
    }
}

static inline void stamp_later(storage_t *r, uint32_t to, uint32_t from,
    uint32_t id)
{
    uint32_t was;
    uint32_t came;

    if (!r->stamps)
        return;
    was = *get_stamp(r, to, id);
    came = *get_stamp(r, from, id);
    if ((int32_t)(came - was) > 0)
        *get_stamp(r, to, id) = came;
}

#endif
