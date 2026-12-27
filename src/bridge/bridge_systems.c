/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "bridge_inside.h"

static bridge_system_row_t get_row(const bridge_world_t *w,
    const bridge_system_t *s)
{
    return ((bridge_system_row_t){ .identity = s->m->identity,
        .name = s->name, .events = s->events, .terms = s->terms,
        .phase = s->observer ? nullptr : w->phases[s->phase],
        .level = s->level,
        .slices = 1u + (uint32_t)s->split
            * (s->m->split - 1u + BRIDGE_CUT(systems_slices)) });
}

int bridge_list_systems(bridge_world_t *w, bridge_system_row_t *out, int max)
{
    bool owner;
    int count = 0;

    if (!bridge_enter(w, &owner))
        return (-1);
    while (owner && count < (int)w->system_count) {
        if (out && count < max)
            out[count] = get_row(w, w->systems[count]);
        count++;
    }
    bridge_leave(w, owner);
    return (owner ? count : -1);
}

static uint32_t find_index(const bridge_world_t *w, const storage_type_t *t)
{
    uint32_t i = 0;

    while (w->listed[i]->type != t)
        i++;
    return (i);
}

static int list_terms(bridge_world_t *w, const bridge_system_t *s,
    bridge_system_term_t *out, int max)
{
    int count = 0;

    while (count < (int)s->terms) {
        if (out && count < max)
            out[count] = (bridge_system_term_t){
                .type = find_index(w, s->asked[count].type),
                .access = s->term[count].writes ? BRIDGE_WRITE : BRIDGE_READ,
                .oper = s->term[count].stated };
        count++;
    }
    return (count);
}

int bridge_system_terms(bridge_world_t *w, uint32_t system,
    bridge_system_term_t *out, int max)
{
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner && system < w->system_count)
        result = list_terms(w, w->systems[system], out, max);
    bridge_leave(w, owner);
    return (result);
}
