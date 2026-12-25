/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_relay_host.h"
#include "bridge_work.h"

static uint32_t walk_names(const relay_olds_t *o, const char *name)
{
    uint32_t i = 0;

    while (i < o->count && strcmp(o->olds[i].name, name)) {
        BRIDGE_WORK();
        i++;
    }
    return (i);
}

uint32_t abi_find_old_name(const relay_olds_t *o, const char *name)
{
    if (BRIDGE_CUT(relay_name_walk))
        return (walk_names(o, name));
    return (schema_find_name(o->names, o->count, name));
}

void abi_sort_olds(relay_olds_t *o)
{
    for (uint32_t i = 0; i < o->count; i++)
        o->names[i] = (schema_name_t){ o->olds[i].name, i };
    schema_sort_names(o->names, o->count);
}
