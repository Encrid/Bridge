/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

    #define PAIR_FIELDS { int32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(pair_t, PAIR_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(pair_t, PAIR_FIELDS);

#if defined(PAIR_CHANGED)
constexpr uint8_t SECOND = BRIDGE_CHANGED;
#else
constexpr uint8_t SECOND = BRIDGE_AND;
#endif

#if defined(PAIR_WALK) || defined(PAIR_WALK_AND)
constexpr uint32_t T_KEPT = BRIDGE_TABLE;
#else
constexpr uint32_t T_KEPT = BRIDGE_SPARSE_SET;
#endif

enum { A, S, T, U };

static uint32_t slot[4];
static uint32_t query[5];
static uint32_t heard;
static uint32_t frame;
static uint64_t id[6];

static void say_walk(const char *what, uint32_t q, int want_s, int want_t)
{
    uint32_t span;
    uint32_t table;
    uint32_t rows = 0;
    uint32_t passed = 0;
    uint64_t e;

    for (uint32_t s = 0; s < bridge_get_span_count(q); s++) {
        span = bridge_get_span(q, s);
        table = bridge_get_span_table(span);
        for (uint32_t r = 0; r < bridge_get_rows(span); r++, rows++) {
            e = bridge_get_entity(table, r);
            passed += (want_s < 0 || bridge_has(slot[S], e) == want_s)
                && (want_t < 0 || bridge_has(slot[T], e) == want_t);
        }
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, what, frame, bridge_get_span_count(q));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "rows", rows, passed);
}

BRIDGE_EXPORT(grow) int grow(void)
{
    static const uint8_t carries[6] = { 3, 7, 1, 6, 2, 4 };
    pair_t v = { 1 };

    frame++;
    for (uint32_t i = 0; frame == 1 && i < 6; i++) {
        id[i] = bridge_spawn();
        for (uint32_t k = 0; k < 3; k++)
            if (carries[i] & (1u << k))
                BRIDGE_ATTACH(id[i], slot[k], v);
    }
    if (frame == 1)
        BRIDGE_ATTACH(id[2], slot[U], v);
    if (frame == 2) {
        BRIDGE_ATTACH(id[0], slot[T], v);
        bridge_detach(id[2], slot[U]);
    }
    if (frame == 3)
        bridge_detach(id[0], slot[T]);
    return (0);
}

BRIDGE_EXPORT(mixed) int mixed(void)
{
    say_walk("mixed", query[0], 1, 0);
    return (0);
}

BRIDGE_EXPORT(both) int both(void)
{
    say_walk("both", query[1], 1, 1);
    return (0);
}

BRIDGE_EXPORT(lead) int lead(void)
{
    say_walk("lead", query[2], 0, -1);
    return (0);
}

BRIDGE_EXPORT(few) int few(void)
{
    say_walk("few", query[3], 1, -1);
    return (0);
}

BRIDGE_EXPORT(none) int none(void)
{
    say_walk("none", query[4], 0, -1);
    return (0);
}

BRIDGE_EXPORT(setter) int setter(void)
{
    return (0);
}

BRIDGE_EXPORT(reader) int reader(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "reader", frame, 0);
    return (0);
}

#if defined(PAIR_WALK) || defined(PAIR_WALK_AND)
    #if defined(PAIR_WALK_AND)
constexpr uint8_t WALKED = BRIDGE_AND;
    #else
constexpr uint8_t WALKED = BRIDGE_OPTIONAL;
    #endif

static void add_none(void)
{
    bridge_term_t t[2] = {{ slot[S], BRIDGE_READ, BRIDGE_NOT, 0 },
        { slot[A], BRIDGE_READ, WALKED, 0 }};

    query[4] = BRIDGE_ADD_SYSTEM("none", "present", t, 2, nullptr, 0,
        nullptr, 0);
}
#endif

#if defined(PAIR_TOUCH_NOT) || defined(PAIR_TOUCH_AND)
    #if defined(PAIR_TOUCH_AND)
constexpr uint8_t READ_S = BRIDGE_AND;
    #else
constexpr uint8_t READ_S = BRIDGE_NOT;
    #endif

static void add_touch(void)
{
    bridge_term_t t[2] = {{ slot[S], BRIDGE_WRITE, BRIDGE_AND, 0 },
        { slot[S], BRIDGE_READ, READ_S, 0 }};

    (void)BRIDGE_ADD_SYSTEM("setter", "update", t, 1, nullptr, 0, nullptr,
        0);
    t[0] = (bridge_term_t){ slot[A], BRIDGE_READ, BRIDGE_AND, 0 };
    (void)BRIDGE_ADD_SYSTEM("reader", "update", t, 2, nullptr, 0, nullptr,
        0);
}
#endif

BRIDGE_EXPORT(hear) int hear(void)
{
    for (uint32_t i = 0; i < bridge_get_trigger_count(heard); i++)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "heard", frame,
            bridge_get_trigger_events(bridge_get_trigger(heard, i)));
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t t[3] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_AND, 0 }, { 0, BRIDGE_READ, BRIDGE_NOT, 0 }};

    frame = 0;
    slot[A] = BRIDGE_COMPONENT("two:A", pair_t, BRIDGE_DELETE, BRIDGE_TABLE);
    slot[S] = BRIDGE_COMPONENT("two:S", pair_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    slot[T] = BRIDGE_COMPONENT("two:T", pair_t, BRIDGE_DELETE, T_KEPT);
    slot[U] = BRIDGE_COMPONENT("two:U", pair_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    (void)BRIDGE_ADD_SYSTEM("grow", "update", nullptr, 0, slot, 4,
        nullptr, 0);
    for (uint32_t k = 0; k < 3; k++)
        t[k].slot = slot[k];
    query[0] = BRIDGE_ADD_SYSTEM("mixed", "present", t, 3, nullptr, 0,
        nullptr, 0);
    heard = BRIDGE_OBSERVER("hear", BRIDGE_ON_ENTER | BRIDGE_ON_LEAVE, &t[1],
        2, nullptr, 0, nullptr, 0);
    t[0] = (bridge_term_t){ slot[S], BRIDGE_READ, BRIDGE_AND, 0 };
    t[1] = (bridge_term_t){ slot[T], BRIDGE_READ, SECOND, 0 };
    query[1] = BRIDGE_ADD_SYSTEM("both", "present", t, 2, nullptr, 0,
        nullptr, 0);
    t[0] = (bridge_term_t){ slot[T], BRIDGE_READ, BRIDGE_CHANGED, 0 };
    t[1] = (bridge_term_t){ slot[S], BRIDGE_READ, BRIDGE_NOT, 0 };
    query[2] = BRIDGE_ADD_SYSTEM("lead", "present", t, 2, nullptr, 0,
        nullptr, 0);
    t[0] = (bridge_term_t){ slot[S], BRIDGE_READ, BRIDGE_AND, 0 };
    t[1] = (bridge_term_t){ slot[U], BRIDGE_READ, BRIDGE_AND, 0 };
    query[3] = BRIDGE_ADD_SYSTEM_AS(BRIDGE_IDLE_SKIP, "few", "present", t, 2,
        nullptr, 0, nullptr, 0);
#if defined(PAIR_WALK) || defined(PAIR_WALK_AND)
    add_none();
#endif
#if defined(PAIR_TOUCH_NOT) || defined(PAIR_TOUCH_AND)
    add_touch();
#endif
    return (0);
}
