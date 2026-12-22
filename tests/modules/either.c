/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

    #define EITHER_FIELDS { int32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(either_t, EITHER_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(either_t, EITHER_FIELDS);

#if defined(EITHER_ONE)
constexpr uint32_t GROUP = 1;
#else
constexpr uint32_t GROUP = 2;
#endif

#if defined(EITHER_SPARSE)
constexpr uint32_t KEPT = BRIDGE_SPARSE_SET;
#else
constexpr uint32_t KEPT = BRIDGE_TOGGLE;
#endif

static uint32_t slot[3];
static uint32_t query;
static uint32_t groups_q;
static uint32_t heard[3];
static uint32_t frame;
static uint64_t id[5];

static void spawn_all(void)
{
    static const uint8_t carries[5] = { 1, 2, 3, 5, 4 };
    either_t v = { 1 };

    for (uint32_t i = 0; i < 5; i++) {
        id[i] = bridge_spawn();
        for (uint32_t k = 0; k < 3; k++)
            if (carries[i] & (1u << k))
                BRIDGE_ATTACH(id[i], slot[k], v);
    }
}

BRIDGE_EXPORT(grow) int grow(void)
{
    either_t v = { 2 };

    frame++;
    if (frame == 1)
        spawn_all();
    if (frame == 2) {
        bridge_detach(id[0], slot[0]);
        BRIDGE_ATTACH(id[0], slot[1], v);
    }
    if (frame == 3)
        bridge_detach(id[1], slot[1]);
    if (frame == 4)
        BRIDGE_ATTACH(id[1], slot[0], v);
    return (0);
}

BRIDGE_EXPORT(walk) int walk(void)
{
    uint32_t rows = 0;

    for (uint32_t s = 0; s < bridge_get_span_count(query); s++)
        rows += bridge_get_rows(bridge_get_span(query, s));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "walk", frame, bridge_get_span_count(query));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "rows", frame, rows);
    return (0);
}

BRIDGE_EXPORT(groups) int groups(void)
{
    uint32_t rows = 0;

    for (uint32_t s = 0; s < bridge_get_span_count(groups_q); s++)
        rows += bridge_get_rows(bridge_get_span(groups_q, s));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "groups", frame,
        bridge_get_span_count(groups_q));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "rows", frame, rows);
    return (0);
}

BRIDGE_EXPORT(toucher) int toucher(void)
{
    return (0);
}

BRIDGE_EXPORT(member) int member(void)
{
    return (0);
}

#if defined(EITHER_GROUPS) || defined(EITHER_JOINED)
    #if defined(EITHER_JOINED)
constexpr uint8_t BETWEEN = BRIDGE_OR;
    #else
constexpr uint8_t BETWEEN = BRIDGE_OPTIONAL;
    #endif

static void add_groups(void)
{
    bridge_term_t t[5] = {{ slot[0], BRIDGE_READ, BRIDGE_OR, 0 },
        { slot[1], BRIDGE_READ, BRIDGE_OR, 0 },
        { slot[2], BRIDGE_READ, BETWEEN, 0 },
        { slot[1], BRIDGE_READ, BRIDGE_OR, 0 },
        { slot[2], BRIDGE_READ, BRIDGE_OR, 0 }};

    groups_q = BRIDGE_ADD_SYSTEM("groups", "present", t, 5, nullptr, 0,
        nullptr, 0);
}
#endif

#if defined(EITHER_TOUCH) || defined(EITHER_TOUCH_R)
    #if defined(EITHER_TOUCH_R)
constexpr uint32_t TOUCHED = 2;
    #else
constexpr uint32_t TOUCHED = 0;
    #endif

static void add_touch(void)
{
    bridge_term_t t[2] = {{ slot[TOUCHED], BRIDGE_WRITE, BRIDGE_AND, 0 },
        { slot[1], BRIDGE_READ, BRIDGE_OR, 0 }};

    (void)BRIDGE_ADD_SYSTEM("toucher", "update", t, 1, nullptr, 0, nullptr,
        0);
    t[0] = (bridge_term_t){ slot[0], BRIDGE_READ, BRIDGE_OR, 0 };
    (void)BRIDGE_ADD_SYSTEM("member", "update", t, 2, nullptr, 0, nullptr,
        0);
}
#endif

BRIDGE_EXPORT(enter) int enter(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "enter", frame,
        bridge_get_trigger_count(heard[0]));
    return (0);
}

BRIDGE_EXPORT(attach) int attach(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "attach", frame,
        bridge_get_trigger_count(heard[1]));
    return (0);
}

BRIDGE_EXPORT(leave) int leave(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "leave", frame,
        bridge_get_trigger_count(heard[2]));
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t t[3] = {{ 0, BRIDGE_READ, BRIDGE_OR, 0 },
        { 0, BRIDGE_READ, BRIDGE_OR, 0 }, { 0, BRIDGE_READ, BRIDGE_NOT, 0 }};

    frame = 0;
    slot[0] = BRIDGE_COMPONENT("or:P", either_t, BRIDGE_DELETE, BRIDGE_TABLE);
    slot[1] = BRIDGE_COMPONENT("or:Q", either_t, BRIDGE_DELETE, KEPT);
    slot[2] = BRIDGE_COMPONENT("or:R", either_t, BRIDGE_DELETE, BRIDGE_TABLE);
    for (uint32_t k = 0; k < 3; k++)
        t[k].slot = slot[k];
    (void)BRIDGE_ADD_SYSTEM("grow", "update", nullptr, 0, slot, 3,
        nullptr, 0);
    heard[0] = BRIDGE_OBSERVER("enter", BRIDGE_ON_ENTER, t, GROUP, nullptr,
        0, nullptr, 0);
    heard[1] = BRIDGE_OBSERVER("attach", BRIDGE_ON_ATTACH, t, 3, nullptr,
        0, nullptr, 0);
    heard[2] = BRIDGE_OBSERVER("leave", BRIDGE_ON_LEAVE, t, 2, nullptr,
        0, nullptr, 0);
    t[2] = (bridge_term_t){ slot[1], BRIDGE_READ, BRIDGE_OR, 0 };
    t[1] = (bridge_term_t){ slot[0], BRIDGE_READ, BRIDGE_OR, 0 };
    t[0] = (bridge_term_t){ slot[2], BRIDGE_READ, BRIDGE_NOT, 0 };
    query = BRIDGE_ADD_SYSTEM_AS(BRIDGE_IDLE_SKIP, "walk", "present", t, 3,
        nullptr, 0, nullptr, 0);
#if defined(EITHER_GROUPS) || defined(EITHER_JOINED)
    add_groups();
#endif
#if defined(EITHER_TOUCH) || defined(EITHER_TOUCH_R)
    add_touch();
#endif
    return (0);
}
