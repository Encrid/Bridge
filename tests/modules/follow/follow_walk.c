/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "follow.h"

void follow_say(enum follow_query q)
{
    uint32_t count = bridge_get_span_count(follow_query[q]);
    uint32_t mask = 0;
    uint64_t id;

    for (uint32_t i = 0; i < count; i++) {
        id = bridge_get_listed(follow_query[q], i);
        for (uint32_t k = 0; k < NAMES; k++)
            mask |= (uint32_t)(follow_ids[k] == id) << k;
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "list", q * 10 + follow_frame, mask);
}

BRIDGE_EXPORT(has) int has(void)
{
    follow_say(HAS);
    return (0);
}

BRIDGE_EXPORT(lacks) int lacks(void)
{
    follow_say(LACKS);
    return (0);
}

BRIDGE_EXPORT(riches) int riches(void)
{
    follow_say(RICHES);
    return (0);
}

BRIDGE_EXPORT(skip) int skip(void)
{
    follow_say(SKIP);
    return (0);
}
