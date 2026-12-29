/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "module.h"
#include "schedule.h"

static bool make_room(module_t *m)
{
    m->workers = calloc(m->split - 1u, sizeof(*m->workers));
    if (!m->workers)
        return (false);
    m->w->worker_count += m->split - 1u;
    return (!schedule_room_slices(m->w));
}

int module_take_slices(module_t *m)
{
    bridge_system_t *s;
    bool any = false;

    for (uint32_t i = 0; i < m->system_count; i++) {
        s = m->systems[i];
        if (!s->split)
            continue;
        s->slices = calloc(m->split, sizeof(*s->slices));
        if (!s->slices)
            return (-1);
        s->slices[0].fn = s->one.fn;
        any = true;
    }
    return (any && !make_room(m) ? -1 : (int)any);
}
