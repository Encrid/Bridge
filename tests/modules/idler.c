/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

    #define MARK_FIELDS { int32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(mark_t, MARK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(mark_t, MARK_FIELDS);

#if defined(IDLE_ZERO)
constexpr uint32_t WALK_IDLE = 0;
#elif defined(IDLE_THREE)
constexpr uint32_t WALK_IDLE = 3;
#else
constexpr uint32_t WALK_IDLE = BRIDGE_IDLE_SKIP;
#endif

#if defined(IDLE_OPTIONAL)
constexpr uint8_t WALK_OPER = BRIDGE_OPTIONAL;
#else
constexpr uint8_t WALK_OPER = BRIDGE_AND;
#endif

#if defined(IDLE_NONE)
constexpr uint32_t WALK_TERMS = 0;
#else
constexpr uint32_t WALK_TERMS = 1;
#endif

static uint32_t mark;
static uint32_t seen;
static uint32_t walk_q;
static uint32_t lone_q;
static uint32_t frame;
static uint64_t held;

static uint32_t count_rows(uint32_t q)
{
    uint32_t rows = 0;

    for (uint32_t s = 0; s < bridge_get_span_count(q); s++)
        rows += bridge_get_rows(bridge_get_span(q, s));
    return (rows);
}

BRIDGE_EXPORT(grow) int grow(void)
{
    mark_t m = { 7 };

    frame++;
    if (frame == 2) {
        held = bridge_spawn();
        BRIDGE_ATTACH(held, mark, m);
        BRIDGE_ATTACH(held, seen, m);
    }
    if (frame == 3)
        bridge_destroy(held);
    return (0);
}

BRIDGE_EXPORT(walk) int walk(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "walk", frame, count_rows(walk_q));
    return (0);
}

BRIDGE_EXPORT(always) int always(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "always", frame, count_rows(walk_q));
    return (0);
}

BRIDGE_EXPORT(lone) int lone(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "lone", frame, count_rows(lone_q));
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t term = { 0, BRIDGE_READ, WALK_OPER, 0 };
    uint32_t changes[2];

    frame = 0;
    held = 0;
    mark = BRIDGE_COMPONENT("idle:Mark", mark_t, BRIDGE_DELETE, BRIDGE_TABLE);
    seen = BRIDGE_COMPONENT("idle:Seen", mark_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    changes[0] = mark;
    changes[1] = seen;
    (void)BRIDGE_ADD_SYSTEM("grow", "update", nullptr, 0, changes, 2,
        nullptr, 0);
    term.slot = mark;
    walk_q = BRIDGE_ADD_SYSTEM_AS(WALK_IDLE, "walk", "present", &term,
        WALK_TERMS, nullptr, 0, nullptr, 0);
    term.oper = BRIDGE_AND;
    (void)BRIDGE_ADD_SYSTEM("always", "present", &term, 1, nullptr, 0,
        nullptr, 0);
    term.slot = seen;
    lone_q = BRIDGE_ADD_SYSTEM_AS(BRIDGE_IDLE_SKIP, "lone", "present", &term,
        1, nullptr, 0, nullptr, 0);
    return (0);
}
