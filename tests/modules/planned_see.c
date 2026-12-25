/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/* What the terms of system k say of a slot: docs/extern, *Access*. */
static uint32_t get_stated(uint32_t k, uint32_t slot)
{
    const bridge_term_t *t = planned.asked[k];
    uint32_t most = 0;

    for (uint32_t i = 0; i < planned.asked_count[k]; i++)
        if (t[i].slot == slot && t[i].oper != BRIDGE_NOT
            && t[i].oper != BRIDGE_TARGET_NOT && t[i].access > most)
            most = t[i].access;
    return (most);
}

/* Whether each entry of the index names a table and a row that can be. */
static bool sees_index(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_entity_t *e = (const void *)(api->shared_base
        + h->entity_index);

    for (uint32_t i = 0; i < h->entities; i++)
        if (e[i].table >= h->tables || (!e[i].table && e[i].row))
            return (false);
    return (true);
}

/*
** Whether the row of access of system k says what its terms say, and the
** index of the entities is whole.
*/
bool planned_see(const test_api_t *api, uint32_t k)
{
    const uint8_t *row = api->private_base + test_get_header(api)->access;
    const uint32_t places = planned.type_count < PLANNED_MOST
        ? planned.type_count : PLANNED_MOST;

    for (uint32_t i = 0; planned.asked_count[k] && i < places; i++)
        if (planned.types[i] < test_get_header(api)->types
            && row[planned.types[i]] != get_stated(k, planned.types[i]))
            return (false);
    return (sees_index(api));
}
