/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "schedule.h"

void schedule_trace(const bridge_system_t *s, enum bridge_trace_step step)
{
    bridge_world_t *w = s->m->w;
    bridge_trace_t t = { s->full, s->full_len, step, s->observer != 0, 0 };

    w->trace(w->trace_ud, &t);
}
