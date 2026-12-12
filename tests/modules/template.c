/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#define HP_FIELDS { uint32_t hp; }

BRIDGE_SCHEMA_STRUCT_TYPE(hp_t, HP_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(hp_t, HP_FIELDS);

#if defined(TEMPLATE_COPIED)
    #define TEMPLATE_ON_CLONE BRIDGE_ON_CLONE_COPY
#else
    #define TEMPLATE_ON_CLONE BRIDGE_ON_CLONE_SKIP
#endif

constexpr uint32_t COPIES = 100;

static uint32_t slot[2];
static uint32_t query[2];
static uint32_t frame;
static uint64_t source;

static void copy(void)
{
    uint64_t from[COPIES];

    for (uint32_t i = 0; i < COPIES; i++)
        from[i] = source;
    (void)bridge_clone(BRIDGE_STATE(bridge_clone_t, COPIES,
        bridge_put(from, sizeof(from)), bridge_take_scratch(sizeof(from))));
}

BRIDGE_EXPORT(make) int make(void)
{
    frame++;
    if (frame == 1) {
        source = bridge_spawn();
        BRIDGE_ATTACH(source, slot[0], ((hp_t){ 7 }));
        bridge_attach(source, slot[1], BRIDGE_ZEROED);
    }
    if (frame == 2)
        copy();
    return (0);
}

static uint32_t count_rows(uint32_t q)
{
    uint32_t rows = 0;

    for (uint32_t s = 0; s < bridge_get_span_count(q); s++)
        rows += bridge_get_rows(bridge_get_span(q, s));
    return (rows);
}

BRIDGE_EXPORT(count) int count(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "tagged", count_rows(query[0]), 0);
    return (0);
}

BRIDGE_EXPORT(bare) int bare(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "untagged", count_rows(query[1]), 0);
    return (0);
}

static int declare(void)
{
    bridge_term_t t[2] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_AND, 0 }};

    slot[0] = BRIDGE_COMPONENT("template:Hp", hp_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[1] = BRIDGE_DECLARE_TAG_AS("template:Template", BRIDGE_DELETE,
        BRIDGE_TABLE, TEMPLATE_ON_CLONE);
    t[0].slot = slot[0];
    t[1].slot = slot[1];
    (void)BRIDGE_ADD_SYSTEM("make", "update", nullptr, 0, slot, 2, nullptr,
        0);
    query[0] = BRIDGE_ADD_SYSTEM("count", "present", t, 2, nullptr, 0,
        nullptr, 0);
    t[1].oper = BRIDGE_NOT;
    query[1] = BRIDGE_ADD_SYSTEM("bare", "present", t, 2, nullptr, 0,
        nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    frame = 0;
    return (declare());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (declare());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
