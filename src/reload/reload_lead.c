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
    return (more);
}

void reload_reach(bridge_world_t *w, uint32_t levels)
{
    uint32_t level = 1;

    while (level <= levels && reach(w, level))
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
    const module_t *m = reloads[j].old;
    uint32_t k = 0;

    for (uint32_t i = 0; i < m->w->type_count; i++)
        m->w->types[i]->level = abi_declares(m, m->w->types[i]);
    reload_reach(m->w, BRIDGE_CUT(reload_group_near) ? 1 : UINT32_MAX);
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
