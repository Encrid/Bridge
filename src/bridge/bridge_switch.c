/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "bridge_inside.h"
#include "say.h"

static int set_now(bridge_world_t *w, uint32_t system, bool on)
{
    if (bridge_check_entry(w) || (BRIDGE_CUT(switch_stopped) && w->stopped_by))
        return (1);
    if (system >= w->system_count) {
        say_error(w, "no system is at place %u: the world lists %u", system,
            w->system_count);
        return (1);
    }
    w->systems[system]->off = !on;
    return (0);
}

int bridge_set_system(bridge_world_t *w, uint32_t system, bool on)
{
    bool owner;
    int result;

    if (!w || !bridge_enter(w, &owner) || !owner)
        return (1);
    result = set_now(w, system, on);
    bridge_leave(w, owner);
    return (result);
}

int bridge_system_on(bridge_world_t *w, uint32_t system)
{
    bool owner;
    int result = -1;

    if (!w || !bridge_enter(w, &owner))
        return (-1);
    if (owner && system < w->system_count)
        result = !w->systems[system]->off;
    bridge_leave(w, owner);
    return (result);
}
