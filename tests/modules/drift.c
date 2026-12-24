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

#if defined(DRIFT_LISTS)
    #define LOAD_FIELDS { BRIDGE_LIST(int32_t, 1) items; }

BRIDGE_SCHEMA_STRUCT_TYPE(load_t, LOAD_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(load_t, LOAD_FIELDS);

static const int32_t TWO[2] = { 4, 5 };
static uint32_t stirring;
static uint32_t stirs;
static uint32_t shakes;
#endif

#if defined(DRIFT_REFS)
    #define LINK_FIELDS { bridge_ref_clear_t to; }

    #define KEEP_FIELDS { bridge_ref_keep_t to; }
    #define TIE_FIELDS { bridge_ref_cascade_t to; bridge_ref_clear_t also; }

BRIDGE_SCHEMA_STRUCT_TYPE(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(keep_t, KEEP_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(keep_t, KEEP_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(tie_t, TIE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(tie_t, TIE_FIELDS);
#endif

#if defined(FEW) || defined(EDGE)
constexpr uint32_t ENTITIES = 15;
#else
constexpr uint32_t ENTITIES = 1500;
#endif

#ifdef EDGE
constexpr uint32_t BARE = 1024;
static uint64_t edge;
#endif

static uint32_t slot[10];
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

#if defined(DRIFT_LISTS)
BRIDGE_EXPORT(stir) int stir(void)
{
    uint32_t span;
    acc_list_t l;

    stirs++;
    for (uint32_t s = 0; s < bridge_get_span_count(stirring); s++) {
        span = bridge_get_span(stirring, s);
        for (uint32_t r = 0; r < bridge_get_rows(span); r++) {
            l = acc_get_list(slot[4], bridge_get_span_table(span), r,
                (uint32_t)offsetof(load_t, items));
            acc_copy_to_shared(l.items, &stirs, 4);
    #if !defined(DRIFT_ALL)
            return (0);
    #endif
        }
    }
    return (0);
}

BRIDGE_EXPORT(shake) int shake(void)
{
    acc_list_t l = acc_get_list(slot[6], 0, 0,
        (uint32_t)offsetof(load_t, items));

    shakes++;
    acc_copy_to_shared(l.items, &shakes, 4);
    return (0);
}
#endif

static void populate(void)
{
    drift_t d = {};
    uint64_t id;
#if defined(DRIFT_REFS)
    uint64_t prev = 0;
#endif
#if defined(DRIFT_LISTS)
    load_t load = { { { bridge_put(TWO, sizeof(TWO)), 2 }, {} } };
#endif

    last = bridge_spawn();
    BRIDGE_ATTACH(last, slot[3], d);
#if defined(DRIFT_BAG)
    BRIDGE_ATTACH(0, slot[6], load);
#endif
    while (d.x < (int32_t)ENTITIES) {
        id = bridge_spawn();
        BRIDGE_ATTACH(id, slot[0], d);
        if (d.x % 2) {
            BRIDGE_ATTACH(id, slot[1], d);
            BRIDGE_ATTACH(id, slot[2], d);
#if defined(DRIFT_LISTS)
            BRIDGE_ATTACH(id, slot[4], load);
            BRIDGE_ATTACH(id, slot[5], d);
#endif
#if defined(DRIFT_REFS)
            BRIDGE_ATTACH(id, slot[7], ((link_t){ prev }));
            BRIDGE_ATTACH(id, slot[8], ((keep_t){ prev }));
#endif
        }
#if defined(DRIFT_REFS)
        prev = id;
#endif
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
#if defined(DRIFT_LISTS)
    slot[4] = BRIDGE_COMPONENT("drift:Load", load_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[5] = BRIDGE_COMPONENT("drift:Spot", drift_t, BRIDGE_DELETE,
        BRIDGE_DIRECT_INDEXED);
    stirring = BRIDGE_ADD_SYSTEM("stir", "update", (&(bridge_term_t){
        slot[4], BRIDGE_WRITE, BRIDGE_AND, 0 }), 1, nullptr, 0, nullptr, 0);
#endif
#if defined(DRIFT_REFS)
    slot[7] = BRIDGE_COMPONENT("drift:Link", link_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[8] = BRIDGE_COMPONENT("drift:Keep", keep_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[9] = BRIDGE_COMPONENT("drift:Tie", tie_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
#endif
#if defined(DRIFT_BAG)
    slot[6] = BRIDGE_COMPONENT("drift:Bag", load_t, BRIDGE_DELETE,
        BRIDGE_SINGLETON);
    t[0].slot = BRIDGE_COMPONENT("drift:Void", drift_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    (void)BRIDGE_ADD_SYSTEM("shake", "update", ((bridge_term_t[2]){{ slot[6],
        BRIDGE_WRITE, BRIDGE_OPTIONAL, 0 }, { t[0].slot, BRIDGE_READ,
        BRIDGE_AND, 0 }}), 2, nullptr, 0, nullptr, 0);
#endif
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
