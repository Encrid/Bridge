/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_subscribe.h"
#include "bridge_cut.h"

static bool is_target(const subscribing_t *g, uint32_t i)
{
    bridge_term_t t;

    memcpy(&t, &g->terms[i], sizeof(t));
    return (t.oper >= BRIDGE_TARGET_AND);
}

static int check_holder(subscribing_t *g, uint32_t i, uint32_t h)
{
    const system_term_t *term = &g->s->term[i];
    const declared_type_t *c;
    bridge_term_t t;

    memcpy(&t, &g->terms[h], sizeof(t));
    c = g->m->declared[t.slot];
    if (t.oper != BRIDGE_AND)
        return (abi_refuse(g->m, "term %u of system '%s': it follows term "
            "%u, which is not of BRIDGE_AND", i, g->name, h));
    if (term->field >= storage_holds_refs(c->type))
        return (abi_refuse(g->m, "term %u of system '%s': it follows "
            "reference %u of '%s', which holds %u that clear or cascade",
            i, g->name, term->field, c->name, storage_holds_refs(c->type)));
    return (0);
}

static int check_one(subscribing_t *g, uint32_t i)
{
    uint32_t h = i;

    while (h && is_target(g, h - 1))
        h--;
    if (!h)
        return (abi_refuse(g->m, "term %u of system '%s': a target term "
            "follows the closest earlier term that is not one, and there is "
            "none", i, g->name));
    g->s->term[i].follows = (h - 1) & (BRIDGE_CUT(follows_narrow)
        ? UINT16_MAX : UINT32_MAX);
    return (check_holder(g, i, h - 1));
}

int abi_check_targets(subscribing_t *g)
{
    bool found = false;

    for (uint32_t i = 0; i < g->count; i++) {
        if (!is_target(g, i))
            continue;
        if (check_one(g, i))
            return (1);
        found = true;
    }
    if (found && g->s->filters)
        return (abi_refuse(g->m, "system '%s': a change of a target is no "
            "change of the walked table, so a system with a target term has "
            "no term of BRIDGE_CHANGED", g->name));
    return (0);
}
