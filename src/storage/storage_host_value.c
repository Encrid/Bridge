/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage.h"
#include "storage_tell.h"
#include "storage_toggled.h"

static int find_value(const storage_t *r, uint64_t id,
    const storage_type_t *type)
{
    if (type->kept == BRIDGE_SINGLETON)
        return (id ? -1 : type->set != 0);
    if (type->kept == BRIDGE_MESSAGE || !id)
        return (-1);
    if (!is_alive(r, id))
        return (BRIDGE_READ_DEAD);
    return (storage_has_type(r, id, type));
}

int storage_read_value(const storage_t *r, uint64_t id,
    const storage_type_t *type, bridge_buffer_t out)
{
    uint32_t value;
    int held;

    if (out.at && out.len < type->size)
        return (-1);
    held = find_value(r, id, type);
    if (held != 1)
        return (held);
    value = get_value(r, (uint32_t)id, type);
    if (out.at && type->size)
        memcpy(out.at, r->w->shared + value, type->size);
    return (is_off(r, (uint32_t)id, type) ? BRIDGE_READ_OFF : 1);
}
