/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_subscribe.h"

static const declared_type_t *get_term(const subscribing_t *g, uint32_t i,
    bridge_term_t *t)
{
    memcpy(t, &g->terms[i], sizeof(*t));
    return (g->m->declared[t->slot]);
}

static bool selects(const bridge_term_t *t)
{
    return (t->oper == BRIDGE_AND || t->oper == BRIDGE_CHANGED
        || t->oper == BRIDGE_OR);
}

static uint32_t find_lead(const subscribing_t *g)
{
    const declared_type_t *c;
    bridge_term_t t;
    uint32_t lead = g->count;

    for (uint32_t i = 0; i < g->count; i++) {
        c = get_term(g, i, &t);
        if (selects(&t) && c->storage <= BRIDGE_TOGGLE
            && c->storage != BRIDGE_SPARSE_SET)
            return (g->count);
        if (selects(&t) && c->storage == BRIDGE_SPARSE_SET && lead == g->count)
            lead = i;
    }
    return (lead);
}

static bool lead_picks(const subscribing_t *g, uint32_t lead)
{
    bridge_term_t t;

    if (lead == g->count)
        return (false);
    (void)get_term(g, lead, &t);
    return (t.oper == BRIDGE_AND);
}

int abi_lead_sparse(subscribing_t *g)
{
    uint32_t lead = find_lead(g);
    bool picks = lead_picks(g, lead);
    const declared_type_t *c;
    bridge_term_t t;

    for (uint32_t i = 0; !g->events && i < g->count; i++) {
        c = get_term(g, i, &t);
        if (i == lead || c->storage != BRIDGE_SPARSE_SET
            || t.oper >= BRIDGE_TARGET_AND)
            continue;
        if (t.oper == BRIDGE_CHANGED)
            return (abi_refuse(g->m, "term %u of system '%s': '%s' is kept "
                "in a sparse set, and only the term that leads the walk is "
                "of BRIDGE_CHANGED", i, g->name, c->name));
        g->asked[i].oper = picks && t.oper == BRIDGE_AND ? STORAGE_PROBED
            : BRIDGE_OPTIONAL;
    }
    return (0);
}
