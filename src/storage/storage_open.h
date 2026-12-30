/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_OPEN_H
    #define BRIDGE_SRC_STORAGE_OPEN_H

    #include "storage_stamp.h"
    #include "storage_value.h"

[[gnu::always_inline]] static inline uint32_t open_value(storage_t *r,
    uint32_t index, const storage_type_t *type)
{
    uint32_t at = get_value(r, index, type);

    if (at)
        stamp_type(r, r->index[index].table, type, r->w->ticks);
    return (at);
}

#endif
