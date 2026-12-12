/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "terms.h"

static uint32_t frame;

static uint32_t first_table(uint32_t q)
{
    if (!bridge_get_span_count(q))
        return (0);
    return (bridge_get_span_table(bridge_get_span(q, 0)));
}

BRIDGE_EXPORT(grow) int grow(void)
{
    count_t v = { 1 };
    uint64_t id[2];

    frame++;
    if (frame != 1)
        return (0);
    id[0] = bridge_spawn();
    id[1] = bridge_spawn();
    BRIDGE_ATTACH(id[0], terms_slot[SA], v);
    BRIDGE_ATTACH(id[1], terms_slot[SA], v);
    BRIDGE_ATTACH(id[1], terms_slot[SB], v);
    BRIDGE_ATTACH(id[0], terms_slot[SB], v);
    return (0);
}

BRIDGE_EXPORT(tie) int tie(void)
{
    uint32_t lead = first_table(terms_query[0]);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "tie leads with a b",
        (uint32_t)(lead == first_table(terms_query[1])),
        (uint32_t)(lead == first_table(terms_query[2])));
    return (0);
}

BRIDGE_EXPORT(only_a) int only_a(void)
{
    return (0);
}

BRIDGE_EXPORT(only_b) int only_b(void)
{
    return (0);
}
