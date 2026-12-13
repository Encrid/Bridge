/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"

int bridge_read_value(bridge_world_t *w, uint64_t id, uint32_t type,
    bridge_buffer_t out)
{
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner && type < w->listed_count)
        result = storage_read_value(w->storage, id, w->listed[type]->type,
            out);
    bridge_leave(w, owner);
    return (result);
}
