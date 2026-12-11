/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

    #define CHG_FIELDS { int32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(chg_t, CHG_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(chg_t, CHG_FIELDS);

static uint32_t slot[3];
static uint32_t query[3];
static uint32_t frame;
static uint64_t one;
static uint64_t two;

static void say_spans(const char *what, uint32_t q)
{
    uint32_t rows = 0;

    for (uint32_t s = 0; s < bridge_get_span_count(q); s++)
        rows += bridge_get_rows(bridge_get_span(q, s));
    BRIDGE_LOG(BRIDGE_LOG_INFO, what, frame, bridge_get_span_count(q));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "rows", frame, rows);
}

BRIDGE_EXPORT(grow) int grow(void)
{
    chg_t v = { (int32_t)++frame };

    if (frame == 1) {
        one = bridge_spawn();
        two = bridge_spawn();
        BRIDGE_ATTACH(one, slot[0], v);
        BRIDGE_ATTACH(two, slot[0], v);
        BRIDGE_ATTACH(two, slot[1], v);
    }
    if (frame == 1 || frame == 5)
        BRIDGE_ATTACH(one, slot[2], v);
#if defined(CHANGED_POKE)
    if (frame == 3)
        BRIDGE_ATTACH(one, slot[1], v);
#else
    if (frame == 3)
        BRIDGE_ATTACH(one, slot[0], v);
#endif
    return (0);
}

BRIDGE_EXPORT(watch) int watch(void)
{
    say_spans("watch", query[0]);
    return (0);
}

BRIDGE_EXPORT(lone) int lone(void)
{
    say_spans("lone", query[1]);
    return (0);
}

BRIDGE_EXPORT(self) int self(void)
{
    say_spans("self", query[2]);
    return (0);
}

BRIDGE_EXPORT(poke) int poke(void)
{
    return (0);
}

static void add_systems(void)
{
    bridge_term_t t[2] = {{ slot[0], BRIDGE_WRITE, BRIDGE_AND, 0 },
        { slot[1], BRIDGE_READ, BRIDGE_NOT, 0 }};

#if defined(CHANGED_POKE)
    (void)BRIDGE_ADD_SYSTEM("poke", "update", t, 2, nullptr, 0, nullptr, 0);
#endif
    t[0] = (bridge_term_t){ slot[0], BRIDGE_READ, BRIDGE_CHANGED, 0 };
#if defined(CHANGED_OBSERVE)
    BRIDGE_OBSERVER("poke", BRIDGE_ON_ENTER, t, 1, nullptr, 0, nullptr, 0);
#endif
    query[0] = BRIDGE_ADD_SYSTEM("watch", "present", t, 1, nullptr, 0,
        nullptr, 0);
    t[0].slot = slot[2];
    query[1] = BRIDGE_ADD_SYSTEM("lone", "present", t, 1, nullptr, 0,
        nullptr, 0);
    t[0] = (bridge_term_t){ slot[1], BRIDGE_WRITE, BRIDGE_CHANGED, 0 };
    query[2] = BRIDGE_ADD_SYSTEM("self", "present", t, 1, nullptr, 0,
        nullptr, 0);
}

BRIDGE_EXPORT(init) int init(void)
{
    frame = 0;
    slot[0] = BRIDGE_COMPONENT("chg:A", chg_t, BRIDGE_DELETE, BRIDGE_TABLE);
    slot[1] = BRIDGE_COMPONENT("chg:B", chg_t, BRIDGE_DELETE, BRIDGE_TABLE);
    slot[2] = BRIDGE_COMPONENT("chg:S", chg_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    (void)BRIDGE_ADD_SYSTEM("grow", "update", nullptr, 0, slot, 3,
        nullptr, 0);
    add_systems();
    return (0);
}
