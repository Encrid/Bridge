/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "chain.h"
#include "offsets_idle.h"

#ifdef CLASH
constexpr uint32_t GOT_C_BEFORE_COUNT = 0;
#else
constexpr uint32_t GOT_C_BEFORE_COUNT = 1;
#endif

static uint32_t a;
static uint32_t b;
static uint32_t c;
static uint32_t on_a;
static uint32_t on_b;
static uint32_t started;
static uint64_t entity;

BRIDGE_EXPORT(start) int start(void)
{
    link_t link = { 1 };

    if (!started)
        BRIDGE_ATTACH(entity, a, link);
    started++;
    return (0);
}

BRIDGE_EXPORT(got_a) int got_a(void)
{
    link_t link = { 2 };

    BRIDGE_LOG(BRIDGE_LOG_INFO, "hop A", 0, 0);
    if (bridge_get_trigger_count(on_a))
        BRIDGE_ATTACH(entity, b, link);
#ifdef REAP
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reap", 0, 0);
    bridge_destroy(entity);
#endif
    return (0);
}

BRIDGE_EXPORT(got_b) int got_b(void)
{
    link_t link = { 3 };

    BRIDGE_LOG(BRIDGE_LOG_INFO, "hop B", 0, 0);
    if (bridge_get_trigger_count(on_b))
        BRIDGE_ATTACH(entity, c, link);
    return (0);
}

BRIDGE_EXPORT(got_c) int got_c(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "hop C", 0, 0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t terms[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};
    int none = 0;

    started = 0;
    a = BRIDGE_COMPONENT("game:LinkA", link_t, BRIDGE_STRIP, BRIDGE_TABLE);
    b = BRIDGE_COMPONENT("game:LinkB", link_t, BRIDGE_STRIP, BRIDGE_TABLE);
    c = BRIDGE_COMPONENT("game:LinkC", link_t, BRIDGE_STRIP, BRIDGE_TABLE);
    BRIDGE_ADD_SYSTEM("start", "update", &none, 0, &a, 1, nullptr, 0);
    terms[0].slot = a;
    on_a = BRIDGE_OBSERVER("got_a", BRIDGE_ON_ENTER, terms, 1, &b, 1,
        nullptr, 0);
    terms[0].slot = b;
    on_b = BRIDGE_OBSERVER("got_b", BRIDGE_ON_ENTER, terms, 1, &c, 1,
        nullptr, 0);
    terms[0].slot = c;
    BRIDGE_OBSERVER("got_c", BRIDGE_ON_ENTER, terms, 1, &c, 1, &on_b,
        GOT_C_BEFORE_COUNT);
    entity = bridge_spawn();
    return (0);
}
