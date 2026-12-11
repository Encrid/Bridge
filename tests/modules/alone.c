/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "alone.h"

    #define MARK_FIELDS { int32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(mark_t, MARK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(mark_t, MARK_FIELDS);

#if defined(ALONE_ZERO)
constexpr uint32_t MAKE_RUN = 0;
#elif defined(ALONE_THREE)
constexpr uint32_t MAKE_RUN = 3;
#else
constexpr uint32_t MAKE_RUN = BRIDGE_RUN_EXCLUSIVE;
#endif

#if defined(ALONE_LOOSE)
constexpr uint32_t COUNT_BEFORE = 0;
#else
constexpr uint32_t COUNT_BEFORE = 1;
#endif

#if defined(ALONE_OUTSIDE)
constexpr uint32_t OUT_SHIFT = 0;
constexpr bool OUT_HEADER = true;
#elif defined(ALONE_ODD)
constexpr uint32_t OUT_SHIFT = 4;
constexpr bool OUT_HEADER = false;
#else
constexpr uint32_t OUT_SHIFT = 0;
constexpr bool OUT_HEADER = false;
#endif

static uint32_t mark;
static uint64_t made;
static uint32_t make_q;
static uint32_t count_q;
static uint32_t frame;

static uint32_t count_rows(uint32_t q)
{
    uint32_t rows = 0;

    for (uint32_t s = 0; s < bridge_get_span_count(q); s++)
        rows += bridge_get_rows(bridge_get_span(q, s));
    return (rows);
}

static void tell_queue(uint64_t id)
{
    uint32_t len = bridge_queued(BRIDGE_HEADER(scratch), 0);
    uint32_t out = bridge_take_scratch(len + 8) + OUT_SHIFT;
    uint32_t got;

    if (OUT_HEADER)
        out = 8;
    got = bridge_queued(out, len);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "queued", got, len);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "first", acc_get_own_64(out) == id,
        acc_get_own_32(out + 8) == mark);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "kind", acc_get_own_32(out + 12),
        acc_get_own_32(out + 24));
    if (len > 32)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "then", acc_get_own_32(out + 44),
            acc_get_own_32(out + 40) == BRIDGE_NO_SLOT);
}

BRIDGE_EXPORT(first) int first(void)
{
    mark_t m = { 5 };

    frame++;
    if (frame == 1)
        BRIDGE_ATTACH(bridge_spawn(), mark, m);
    return (0);
}

BRIDGE_EXPORT(make) int make(void)
{
    mark_t m = { 7 };
    uint64_t id;

    BRIDGE_LOG(BRIDGE_LOG_INFO, "make", frame, count_rows(make_q));
    if (frame > 2)
        return (0);
    id = bridge_spawn();
    BRIDGE_ATTACH(id, mark, m);
    if (frame == 2)
        bridge_destroy(made);
    made = id;
    tell_queue(id);
    return (0);
}

BRIDGE_EXPORT(count) int count(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "count", frame, count_rows(count_q));
    return (0);
}

int alone_register(void)
{
    bridge_term_t term = { 0, BRIDGE_READ, BRIDGE_AND, 0 };
    uint32_t slots[1];

    (void)BRIDGE_COMPONENT("alone:Seen", mark_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    mark = BRIDGE_COMPONENT("alone:Mark", mark_t, BRIDGE_DELETE, BRIDGE_TABLE);
    term.slot = mark;
    slots[0] = BRIDGE_ADD_SYSTEM("first", "update", nullptr, 0, &mark, 1,
        nullptr, 0);
    make_q = BRIDGE_ADD_SYSTEM_RUN(BRIDGE_IDLE_RUN, MAKE_RUN, "make",
        "update", &term, 1, &mark, 1, slots, 1);
    slots[0] = make_q;
    count_q = BRIDGE_ADD_SYSTEM("count", "update", &term, 1, nullptr, 0,
        slots, COUNT_BEFORE);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    frame = 0;
    made = 0;
    return (alone_register());
}
