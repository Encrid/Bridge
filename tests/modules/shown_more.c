/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "shown.h"

#ifndef SHOWN_BEFORE
# define SHOWN_BEFORE 1
#endif

static uint64_t g_lone;
static uint32_t g_world;
static uint32_t g_heard;

BRIDGE_EXPORT(empty) int empty(void)
{
    if (!g_lone)
        return (0);
    bridge_destroy(g_lone);
    bridge_detach(0, g_world);
    g_lone = 0;
    return (0);
}

BRIDGE_EXPORT(heard) int heard(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "heard",
        bridge_get_trigger_count(g_heard), 0);
#if defined(SHOWN_HEARD)
    for (uint32_t i = 0; i < bridge_get_trigger_count(g_heard); i++)
        bridge_destroy(bridge_get_trigger_id(bridge_get_trigger(g_heard, i))
            + (1ull << 32));
#endif
    return (0);
}

BRIDGE_EXPORT(first) int first(void)
{
    return (0);
}

BRIDGE_EXPORT(second) int second(void)
{
    return (0);
}

void shown_add_systems(const uint32_t *s, uint64_t lone)
{
    bridge_term_t one[1] = {{ s[0], BRIDGE_READ, BRIDGE_AND, 0 }};
    bridge_term_t three[3] = {{ s[0], BRIDGE_WRITE, BRIDGE_AND, 0 },
        { s[1], BRIDGE_READ, BRIDGE_NOT, 0 },
        { s[2], BRIDGE_READ, BRIDGE_OPTIONAL, 0 }};
    int none = 0;
    uint32_t before[2];

    g_lone = lone;
    g_world = s[5];
    before[1] = BRIDGE_ADD_SYSTEM("empty", "update", &none, 0, &g_world, 1,
        nullptr, 0);
    g_heard = BRIDGE_OBSERVER("heard", BRIDGE_ON_ENTER, one, 1, nullptr, 0,
        nullptr, 0);
    before[0] = BRIDGE_ADD_SYSTEM("first", "update", one, 1, nullptr, 0,
        nullptr, 0);
    BRIDGE_ADD_SYSTEM("second", "update", three, 3, nullptr, 0, before,
        SHOWN_BEFORE);
}
