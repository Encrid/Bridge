/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "reload.h"

static void hold(const module_t *m)
{
    for (uint32_t i = 0; i < m->declared_count + m->asked_count; i++)
        m->declared[i]->level = 1;
}

static bool is_replaced(const reloading_t *reloads, uint32_t count,
    const module_t *m)
{
    uint32_t i = 0;

    while (i < count && reloads[i].old != m)
        i++;
    return (i < count);
}

static void find_held(const reloading_t *reloads, uint32_t count)
{
    bridge_world_t *w = reloads[0].w;

    for (uint32_t i = 0; i < w->type_count; i++)
        w->types[i]->level = 0;
    for (const module_t *m = w->modules; m; m = m->next) {
        if (!is_replaced(reloads, count, m))
            hold(m);
    }
    for (uint32_t i = 0; i < count; i++)
        hold(reloads[i].n);
    reload_reach(w, UINT32_MAX);
}

static const declared_type_t *get_relaid(const declared_type_t *c)
{
    const declared_type_t *relaid = nullptr;

    if (!c->level || c->superseded || BRIDGE_CUT(reload_left))
        return (nullptr);
    for (uint32_t k = 0; k < c->dep_count && !relaid; k++)
        relaid = c->deps[k]->superseded && c->deps[k]->runs ? c->deps[k]
            : nullptr;
    return (relaid);
}

int reload_check_left(const reloading_t *reloads, uint32_t count,
    backend_err_t *err)
{
    const bridge_world_t *w = reloads[0].w;
    const declared_type_t *relaid = nullptr;
    uint32_t i = 0;

    find_held(reloads, count);
    while (i < w->type_count && !relaid)
        relaid = get_relaid(w->types[i++]);
    if (!relaid)
        return (0);
    i--;
    return (module_fail(err, "type '%s' has a field of '%s', which has "
        "another component layout here, and no module of the reload declares "
        "'%s' again", w->types[i]->name, relaid->name, w->types[i]->name));
}
