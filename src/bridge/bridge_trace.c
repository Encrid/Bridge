/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"

int bridge_set_trace(bridge_world_t *w, bridge_trace_fn_t fn, void *ud)
{
    if (!w || !bridge_own(w))
        return (1);
    w->trace = fn;
    w->trace_ud = fn ? ud : nullptr;
    bridge_leave(w, true);
    return (0);
}
