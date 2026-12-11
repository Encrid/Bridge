/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_subscribe.h"

static enum bridge_oper get_oper(const subscribing_t *g, uint32_t i)
{
    bridge_term_t t;

    if (i >= g->count)
        return (BRIDGE_AND);
    memcpy(&t, &g->terms[i], sizeof(t));
    return (t.oper);
}

int abi_check_member(subscribing_t *g, const declared_type_t *c)
{
    if (c->storage == BRIDGE_TABLE || c->storage == BRIDGE_TOGGLE)
        return (0);
    return (abi_refuse(g->m, "%s: '%s' is kept in no table, and a group of "
        "BRIDGE_OR selects tables", g->of, c->name));
}

int abi_check_groups(subscribing_t *g)
{
    uint32_t i = 0;
    uint32_t start;

    while (i < g->count) {
        start = i;
        while (get_oper(g, i) == BRIDGE_OR)
            i++;
        if (i - start == 1)
            return (abi_refuse(g->m, "term %u of %s '%s' is a group of "
                "BRIDGE_OR alone, which BRIDGE_AND states", start, g->what,
                g->name));
        i += i == start;
    }
    return (0);
}
