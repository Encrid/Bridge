/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "bridge_inside.h"
#include "reload.h"

int reload_apply_waiting(const reloading_t *reloads, uint32_t count)
{
    bridge_world_t *w = reloads->w;

    block_note_told(w);
    if (!block_has_queued(w) || BRIDGE_CUT(reload_waits))
        return (0);
    block_barrier(w);
    if (reload_check_stop(reloads, count))
        return (1);
    if (!block_has_queued(w) || BRIDGE_CUT(reload_chains))
        return (0);
    return (reload_refuse(reloads, "the observers of its barrier queued "
        "changes again, past the %u passes of observer_passes, and these wait "
        "for the next barrier", w->observer_passes));
}
