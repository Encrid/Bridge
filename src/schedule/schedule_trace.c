/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "schedule.h"

void schedule_trace(const bridge_system_t *s, enum bridge_trace_step step)
{
    bridge_world_t *w = s->m->w;
    bridge_trace_t t = { s->full, s->full_len, step, s->observer != 0, 0, 0 };
    bool moves = BRIDGE_CUT(trace_name_moves);

    if (moves && step == BRIDGE_TRACE_END)
        t.name += s->full_len + 1u;
    w->trace(w->trace_ud, &t);
}

void schedule_trace_barrier(bridge_world_t *w, enum bridge_trace_step step)
{
    bridge_trace_t t = { "barrier", 7, step, 0, 1, 0 };

    w->trace(w->trace_ud, &t);
}
