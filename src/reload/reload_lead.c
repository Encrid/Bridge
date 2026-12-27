/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "reload.h"

static bool reach(bridge_world_t *w, uint32_t level)
{
    const declared_type_t *c;
    declared_type_t *held;
    bool more = false;

    for (uint32_t i = 0; i < w->type_count; i++) {
        c = w->types[i];
        for (uint32_t k = 0; c->level == level && k < c->dep_count; k++) {
            held = c->deps[k];
            more |= !held->level;
            held->level = held->level ? held->level : level + 1;
        }
    }
    return (more && !BRIDGE_CUT(reload_group_near));
}

static void reach_fields(const module_t *m)
{
    bridge_world_t *w = m->w;
    uint32_t level = 1;

    for (uint32_t i = 0; i < w->type_count; i++)
        w->types[i]->level = abi_declares(m, w->types[i]);
    while (reach(w, level))
        level++;
}

static bool waits_for(const module_t *m, const module_t *o)
{
    const uint32_t end = m->declared_count + m->asked_count;
    bool of = false;

    for (uint32_t i = 0; i < end; i++)
        of |= !m->policy[i] && abi_declares(o, m->declared[i]);
    for (uint32_t i = 0; i < o->declared_count; i++)
        of |= o->policy[i] && o->declared[i]->level > 1
            && !BRIDGE_CUT(reload_group_field);
    return (of && !BRIDGE_CUT(reload_group_finder));
}

static bool waits(const reloading_t *reloads, uint32_t count, uint32_t j)
{
    uint32_t k = 0;

    reach_fields(reloads[j].old);
    while (k < count && !waits_for(reloads[j].old, reloads[k].old))
        k++;
    return (k < count);
}

void reload_lead(reloading_t *reloads, uint32_t count)
{
    reloading_t r;
    uint32_t j;

    for (uint32_t i = 0; i < count; i++) {
        j = 0;
        while (j < count - i && waits(reloads + i, count - i, j))
            j++;
        j = j < count - i ? i + j : i;
        r = reloads[j];
        memmove(&reloads[i + 1], &reloads[i], (j - i) * sizeof(r));
        reloads[i] = r;
    }
}
