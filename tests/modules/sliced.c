/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"
#include "sliced.h"
#include "platform.h"

#if defined(SLICED_PIN) && !defined(SLICED_SHARED)
constexpr uint32_t SEED_RUN = BRIDGE_RUN_PINNED;
#else
constexpr uint32_t SEED_RUN = BRIDGE_RUN_SHARED;
#endif

#if defined(SLICED_NONE)
constexpr uint32_t ITEMS = 0;
#elif defined(SLICED_FEW)
constexpr uint32_t ITEMS = 2;
#else
constexpr uint32_t ITEMS = 10;
#endif

#ifdef SLICED_TOUCH
constexpr bool EACH_FRAME = true;
#else
constexpr bool EACH_FRAME = false;
#endif

#ifdef SLICED_CHANGED
constexpr enum bridge_oper WALK_OPER = BRIDGE_CHANGED;
#else
constexpr enum bridge_oper WALK_OPER = BRIDGE_AND;
#endif

#define BORN_FIELDS { int32_t n; }
BRIDGE_SCHEMA_STRUCT_TYPE(born_t, BORN_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(born_t, BORN_FIELDS);

static uint32_t item;
static uint32_t born;
static uint32_t walk_q;
static uint32_t tell_q;
static uint32_t frame;

#if defined(SLICED_HOLLOW)
TEST_EXPORT void test_copy_nothing(void)
{
}
#elif defined(SLICED_COPY_FAILS)
TEST_EXPORT void test_copy_fails(void)
{
}
#elif defined(SLICED_BLIND)
TEST_EXPORT void test_copy_blind(void)
{
}
#endif

BRIDGE_EXPORT(seed) int seed(void)
{
    born_t b = { 0 };

    frame++;
#ifdef SLICED_PIN
    BRIDGE_LOG(BRIDGE_LOG_INFO, "pin", get_thread_id(), 0);
#endif
#if defined(SLICED_ALLOC) || defined(SLICED_KEEP)
    (void)bridge_alloc(8);
#endif
#ifdef SLICED_LATE
    if (frame == 2)
        sliced_find();
#endif
    for (uint32_t i = 0; (frame == 1 || EACH_FRAME) && i < ITEMS; i++) {
        b.n = (int32_t)i;
        BRIDGE_ATTACH(bridge_spawn(), item, b);
    }
    return (0);
}

#ifdef SLICED_STALE
static uint32_t first_access[4];

static void keep_first_access(uint32_t slice)
{
    if (!first_access[slice])
        first_access[slice] = BRIDGE_HEADER(access);
    if (slice)
        acc_set_own_32(offsetof(bridge_header_t, access),
            first_access[slice]);
}
#endif

#ifdef SLICED_GET
static int sum_slice(uint64_t from, uint64_t to, uint32_t slice)
{
    uint32_t span = bridge_get_span(walk_q, 0);
    uint32_t sum = 0;

#ifdef SLICED_STALE
    keep_first_access(slice);
#endif
    for (uint64_t r = from; r < to; r++)
        sum += (uint32_t)BRIDGE_GET(born_t, n, item,
            bridge_get_span_table(span), (uint32_t)r);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "sum", slice, sum);
    return (0);
}
#endif

static uint64_t walk_rows(uint64_t slice)
{
    (void)slice;
#ifdef SLICED_WHERE
    sleep_tenth();
    BRIDGE_LOG(BRIDGE_LOG_INFO, "where", (uint32_t)slice, get_thread_id());
#endif
#ifdef SLICED_SPEND
    test_get_table()->spend(test_get_table(), (slice + 1) * 3);
#endif
#ifdef SLICED_CHANGED
    BRIDGE_LOG(BRIDGE_LOG_INFO, "spans", (uint32_t)slice,
        bridge_get_span_count(walk_q));
    if (!bridge_get_span_count(walk_q))
        return (0);
#endif
    return (bridge_get_rows(bridge_get_span(walk_q, 0)));
}

BRIDGE_EXPORT(walk) int walk(void)
{
    uint32_t at = acc_get_own_32(BRIDGE_SLICE_AT);
    bool split = BRIDGE_HEADER(size) == BRIDGE_HEADER_SPLIT;
    uint64_t slice = split ? at & 0xFFFFu : 0;
    uint64_t slices = split ? at >> 16 : 1;
    uint64_t n = walk_rows(slice);
    born_t b = { (int32_t)slice };

    BRIDGE_LOG(BRIDGE_LOG_INFO, "slice", (uint32_t)slice,
        test_get_table()->own[0]);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "rows", (uint32_t)(n * slice / slices),
        (uint32_t)(n * (slice + 1) / slices));
    BRIDGE_ATTACH(bridge_spawn(), born, b);
#if defined(SLICED_FAIL)
    return (slice ? 7 : 0);
#elif defined(SLICED_ALLOC)
    return ((int)bridge_alloc(8) * 0);
#elif defined(SLICED_FIND)
    sliced_find();
    return (0);
#elif defined(SLICED_GET)
    return (sum_slice(n * slice / slices, n * (slice + 1) / slices,
        (uint32_t)slice));
#elif defined(SLICED_END)
    return (slice ? BRIDGE_END : 0);
#elif defined(SLICED_AGAIN)
    return (slice ? BRIDGE_AGAIN : 0);
#else
    return (0);
#endif
}

BRIDGE_EXPORT(tell) int tell(void)
{
    uint32_t span = bridge_get_span(tell_q, 0);
    uint32_t rows = bridge_get_rows(span);

    for (uint32_t r = 0; r < rows && r < 3; r++)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "born", r,
            (uint32_t)BRIDGE_GET(born_t, n, born, bridge_get_span_table(span),
            r));
    return (0);
}

int sliced_register(uint8_t own)
{
    bridge_term_t term = { 0, BRIDGE_READ, BRIDGE_AND, 0 };
    uint32_t before[1];

    test_get_table()->own[0] = own;
    item = BRIDGE_COMPONENT("sliced:Item", born_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    born = BRIDGE_COMPONENT("sliced:Born", born_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    before[0] = BRIDGE_ADD_SYSTEM_RUN(BRIDGE_IDLE_RUN, SEED_RUN, "seed",
        "update", nullptr, 0, &item, 1, nullptr, 0);
    term.slot = item;
    term.oper = WALK_OPER;
    walk_q = BRIDGE_ADD_SYSTEM_RUN(BRIDGE_IDLE_SKIP, BRIDGE_RUN_SPLIT, "walk",
        "update", &term, 1, &born, 1, before, 1);
    term.slot = born;
    term.oper = BRIDGE_AND;
    tell_q = BRIDGE_ADD_SYSTEM_AS(BRIDGE_IDLE_SKIP, "tell", "present", &term,
        1, nullptr, 0, nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    frame = 0;
    sliced_fill();
#ifdef SLICED_STALE
    for (uint32_t i = 0; i < 4; i++)
        first_access[i] = 0;
#endif
    return (sliced_register(42));
}
