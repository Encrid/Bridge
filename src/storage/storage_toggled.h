/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_TOGGLED_H
    #define BRIDGE_SRC_STORAGE_TOGGLED_H

    #include "bridge_cut.h"
    #include "storage_reach.h"
    #include "storage_view.h"

static inline bool is_off(const storage_t *r, uint32_t index,
    const storage_type_t *type)
{
    uint32_t t;

    if (type->kept != BRIDGE_TOGGLE)
        return (false);
    t = r->index[index].table;
    return (!is_on(r, get_columns(r, t)[type->id], r->tables[t].room,
        r->index[index].row));
}

static inline void turn_on(storage_t *r, uint32_t index,
    const storage_type_t *type)
{
    uint32_t t = r->index[index].table;
    uint32_t column = t ? get_columns(r, t)[type->id] : 0;

    if (column && !BRIDGE_CUT(storage_toggle_again))
        turn_row(r, get_bits(column, r->tables[t].room), r->index[index].row,
            true);
}

static inline void turn_off(storage_t *r, uint32_t index,
    const storage_type_t *type)
{
    uint32_t t = r->index[index].table;

    if (type->kept == BRIDGE_TOGGLE)
        turn_row(r, get_bits(get_columns(r, t)[type->id], r->tables[t].room),
            r->index[index].row, false);
}

#endif
