/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "bridge_inside.h"

static uint32_t count_ids(const module_t *m)
{
    bool cut = BRIDGE_CUT(usage_ids);
    uint32_t ids = m->id_count - m->id_next * !cut;

    for (uint32_t i = 0; m->workers && i + 1u < m->split; i++)
        ids += (m->workers[i]->id_count - m->workers[i]->id_next) * !cut;
    return (ids);
}

int bridge_module_usage_now(bridge_world_t *w, bridge_module_usage_row_t *out,
    int max)
{
    const module_t *m = w->modules;
    int count = 0;

    while (m) {
        if (out && count < max) {
            out[count].identity = m->identity;
            out[count].persistent = m->arena_share;
            out[count].systems = m->system_count;
            out[count].observers = m->observer_count;
            out[count].entities = count_ids(m);
            out[count].spans = m->spans_len;
            out[count].spans_peak = m->spans_peak;
            out[count].pad = 0;
        }
        count++;
        m = m->next;
    }
    return (count);
}

int bridge_module_usage(bridge_world_t *w, bridge_module_usage_row_t *out,
    int max)
{
    bool owner;
    int result;

    if (!bridge_enter(w, &owner))
        return (-1);
    result = bridge_module_usage_now(w, out, max);
    bridge_leave(w, owner);
    return (result);
}
