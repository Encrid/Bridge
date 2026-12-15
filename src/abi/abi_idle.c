/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_subscribe.h"

int abi_check_idle(const subscribing_t *g)
{
    bool selects = false;
    bridge_term_t t;

    if (g->events)
        return (0);
    if (g->idle != BRIDGE_IDLE_RUN && g->idle != BRIDGE_IDLE_SKIP)
        return (abi_refuse(g->m, "system '%s' states idle %u, which is "
            "neither BRIDGE_IDLE_RUN nor BRIDGE_IDLE_SKIP", g->name, g->idle));
    for (uint32_t i = 0; i < g->count; i++) {
        memcpy(&t, &g->terms[i], sizeof(t));
        selects = selects || t.oper == BRIDGE_AND
            || t.oper == BRIDGE_CHANGED || t.oper == BRIDGE_OR;
    }
    if (g->idle == BRIDGE_IDLE_SKIP && !selects)
        return (abi_refuse(g->m, "system '%s' skips when idle, and no term "
            "of BRIDGE_AND, BRIDGE_CHANGED or BRIDGE_OR selects a row for it",
            g->name));
    return (0);
}

int abi_check_run(const subscribing_t *g)
{
    if (g->events || g->run == BRIDGE_RUN_SHARED
        || g->run == BRIDGE_RUN_EXCLUSIVE || g->run == BRIDGE_RUN_SPLIT
        || g->run == BRIDGE_RUN_PINNED)
        return (0);
    return (abi_refuse(g->m, "system '%s' states run %u, which is not "
        "BRIDGE_RUN_SHARED, BRIDGE_RUN_EXCLUSIVE, BRIDGE_RUN_SPLIT or "
        "BRIDGE_RUN_PINNED", g->name, g->run));
}
