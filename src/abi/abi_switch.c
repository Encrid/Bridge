/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_subscribe.h"

bool abi_was_off(const subscribing_t *g)
{
    const module_t *old = g->m->reloads;
    bridge_system_t *const *list;
    uint32_t count;

    if (!old)
        return (false);
    list = g->events ? old->observers : old->systems;
    count = g->events ? old->observer_count : old->system_count;
    for (uint32_t i = 0; i < count; i++) {
        if (!strcmp(list[i]->name, g->name))
            return (list[i]->off);
    }
    return (false);
}
