/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"

int bridge_set_trace(bridge_world_t *w, bridge_trace_fn_t fn, void *ud)
{
    bool owner;

    if (!w || !bridge_enter(w, &owner) || !owner)
        return (1);
    w->trace = fn;
    w->trace_ud = fn ? ud : nullptr;
    bridge_leave(w, owner);
    return (0);
}
