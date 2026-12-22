/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#define DRIFT_FIELDS { int32_t x; }

BRIDGE_SCHEMA_STRUCT_TYPE(drift_t, DRIFT_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(drift_t, DRIFT_FIELDS);

#if defined(FEW) || defined(EDGE)
constexpr uint32_t ENTITIES = 15;
#else
constexpr uint32_t ENTITIES = 1500;
#endif

#ifdef EDGE
constexpr uint32_t BARE = 1024;
static uint64_t edge;
#endif

static uint32_t slot[4];
static uint32_t moving;
static uint64_t last;

BRIDGE_EXPORT(drift) int drift(void)
{
    uint32_t span;
    uint32_t table;

    for (uint32_t s = 0; s < bridge_get_span_count(moving); s++) {
        span = bridge_get_span(moving, s);
        table = bridge_get_span_table(span);
        for (uint32_t r = 0; r < bridge_get_rows(span); r++)
            BRIDGE_SET(drift_t, x, slot[0], table, r,
                BRIDGE_GET(drift_t, x, slot[0], table, r) + 1);
    }
    return (0);
}

BRIDGE_EXPORT(churn) int churn(void)
{
    drift_t d = { 7 };

    if (last)
        bridge_destroy(last);
    last = bridge_spawn();
    BRIDGE_ATTACH(last, slot[0], d);
    BRIDGE_ATTACH(last, slot[3], d);
#ifdef EDGE
    bridge_destroy(edge);
    edge = bridge_spawn();
#endif
    return (0);
}

static void populate(void)
{
    drift_t d = {};
    uint64_t id;

    last = bridge_spawn();
    BRIDGE_ATTACH(last, slot[3], d);
    while (d.x < (int32_t)ENTITIES) {
        id = bridge_spawn();
        BRIDGE_ATTACH(id, slot[0], d);
        if (d.x % 2) {
            BRIDGE_ATTACH(id, slot[1], d);
            BRIDGE_ATTACH(id, slot[2], d);
        }
        d.x++;
    }
#ifdef EDGE
    for (uint32_t i = 0; i < BARE; i++)
        edge = bridge_spawn();
#endif
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t t[1] = {{ 0, BRIDGE_WRITE, BRIDGE_AND, 0 }};

    last = 0;
    slot[0] = BRIDGE_COMPONENT("drift:Pos", drift_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[1] = BRIDGE_COMPONENT("drift:Mark", drift_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[2] = BRIDGE_COMPONENT("drift:Lit", drift_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE);
    slot[3] = BRIDGE_COMPONENT("drift:Heavy", drift_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    t[0].slot = slot[0];
    moving = BRIDGE_ADD_SYSTEM("drift", "update", t, 1, nullptr, 0, nullptr,
        0);
    (void)BRIDGE_ADD_SYSTEM("churn", "update", nullptr, 0, slot, 4, nullptr,
        0);
    populate();
    return (0);
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (1);
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
