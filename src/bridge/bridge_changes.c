/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"

int64_t bridge_read_tick(bridge_world_t *w)
{
    bool owner;
    int64_t result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner)
        result = w->ticks;
    bridge_leave(w, owner);
    return (result);
}

int bridge_read_changes(bridge_world_t *w, uint32_t since,
    bridge_changed_t *out, int max)
{
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner && w->track_changes)
        result = storage_list_changes(w->storage, since, out, max);
    bridge_leave(w, owner);
    return (result);
}
