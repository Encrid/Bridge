/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "bridge_inside.h"

void bridge_give_turns(bridge_world_t *w, uint32_t turns, uint32_t barriers)
{
    bool cut = BRIDGE_CUT(refused_turns);

    if (!cut)
        w->turns = w->barriers == barriers ? turns : 0;
}
