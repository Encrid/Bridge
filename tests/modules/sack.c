/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#if defined(SACK_OTHER)
    #define SACK_POINT other_t
#else
    #define SACK_POINT point_t
#endif
#if defined(SACK_WIDE)
    #define SACK_EXTRA uint32_t extra;
#else
    #define SACK_EXTRA
#endif
    #define POINT_FIELDS { int32_t x; int32_t y; }
    #define SACK_FIELDS { SACK_EXTRA BRIDGE_LIST(uint32_t, 2) items; \
        BRIDGE_LIST(SACK_POINT, 1) points; bridge_text_t name; }
    #define PACK_FIELDS { BRIDGE_LIST(uint32_t, 1) items; }

BRIDGE_SCHEMA_STRUCT_TYPE(point_t, POINT_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(point_t, POINT_FIELDS);
#if defined(SACK_OTHER)
BRIDGE_SCHEMA_STRUCT_TYPE(other_t, POINT_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(other_t, POINT_FIELDS);
#endif
BRIDGE_SCHEMA_STRUCT_TYPE(sack_t, SACK_FIELDS);
#if defined(SACK_SHORT)
static const char sack_t_desc[] = "{ struct { bridge_items_t head; "
    "uint16_t items[4]; } items; struct { bridge_items_t head; "
    "point_t items[1]; } points; bridge_text_t name; }";
#elif defined(SACK_FLAT)
static const char sack_t_desc[] = "{ uint32_t items[6]; struct { "
    "bridge_items_t head; point_t items[1]; } points; bridge_text_t name; }";
#else
BRIDGE_SCHEMA_STRUCT_DESC(sack_t, SACK_FIELDS);
#endif
BRIDGE_SCHEMA_STRUCT_TYPE(pack_t, PACK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(pack_t, PACK_FIELDS);

static const uint32_t FIVE[5] = { 1, 2, 3, 4, 5 };
static const uint32_t THREE[3] = { 9, 9, 9 };
[[maybe_unused]] static const uint32_t ITEMS = (uint32_t)offsetof(sack_t, items);
static uint32_t slot[2];
static uint32_t query[2];
static uint32_t frame;
static uint64_t ids[5];
static uint32_t heads[2];
static bool forged;
static bool packed;

static uint32_t add_items(uint32_t s, uint32_t at, uint32_t count,
    uint32_t table)
{
    uint32_t field = s == slot[0] ? (uint32_t)offsetof(sack_t, items.items)
        : (uint32_t)offsetof(pack_t, items.items);
    uint32_t row = s == slot[0] ? table >> 16 : 0;
    uint32_t sum = 0;

    table = s == slot[0] ? table & 0xFFFF : 0;
    for (uint32_t i = 0; i < count; i++)
        sum += at ? acc_get_shared_32(at + 4 * i) : acc_get_32(s, table, row,
            field + 4 * i);
    return (sum);
}

static void say_row(uint32_t table, uint32_t row)
{
    uint32_t at = BRIDGE_GET(sack_t, items.head.at, slot[0], table, row);
    uint32_t count = BRIDGE_GET(sack_t, items.head.count, slot[0], table,
        row);

    if (acc_get_entity(table, row) == ids[4])
        heads[0] = at;
    BRIDGE_LOG(BRIDGE_LOG_INFO, "bag", count, add_items(slot[0], at, count,
        row << 16 | table));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "room", BRIDGE_GET(sack_t, items.head.room,
        slot[0], table, row), at != 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "name", BRIDGE_GET(sack_t, name.len, slot[0],
        table, row), BRIDGE_GET(sack_t, name.room, slot[0], table, row));
}

BRIDGE_EXPORT(show) int show(void)
{
    for (uint32_t s = 0; s < bridge_get_span_count(query[0]); s++) {
        uint32_t span = bridge_get_span(query[0], s);

        for (uint32_t r = 0; r < bridge_get_rows(span); r++)
            say_row(bridge_get_span_table(span), r);
    }
    return (0);
}

BRIDGE_EXPORT(peek) int peek(void)
{
    uint32_t at;
    uint32_t count;

    if (!packed)
        return (0);
    at = BRIDGE_GET(pack_t, items.head.at, slot[1], 0, 0);
    count = BRIDGE_GET(pack_t, items.head.count, slot[1], 0, 0);
    heads[1] = at;
    BRIDGE_LOG(BRIDGE_LOG_INFO, "pack", count, add_items(slot[1], at, count,
        0));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "packroom", BRIDGE_GET(pack_t,
        items.head.room, slot[1], 0, 0), at != 0);
    return (0);
}

static void forge_row(uint32_t table, uint32_t row)
{
    uint64_t id = acc_get_entity(table, row);
    uint32_t at = BRIDGE_GET(sack_t, items.head.at, slot[0], table, row);

    if (id == ids[0])
        at = heads[0];
    else if (id == ids[1])
        at += 16;
    else if (id == ids[2])
        at = heads[1];
    else if (id == ids[3])
        at = UINT32_MAX - 15;
    if (id == ids[2])
        BRIDGE_SET(sack_t, items.head.count, slot[0], table, row, 3u);
    BRIDGE_SET(sack_t, items.head.at, slot[0], table, row, at);
}

BRIDGE_EXPORT(forge) int forge(void)
{
    if (forged || !heads[0] || !heads[1])
        return (0);
    forged = true;
    for (uint32_t s = 0; s < bridge_get_span_count(query[1]); s++) {
        uint32_t span = bridge_get_span(query[1], s);

        for (uint32_t r = 0; r < bridge_get_rows(span); r++)
            forge_row(bridge_get_span_table(span), r);
    }
    return (0);
}

[[maybe_unused]] static void resize(uint32_t s, uint64_t id, uint32_t field, uint32_t room)
{
    bridge_resize(BRIDGE_STATE(bridge_resize_t, s, id, field, room));
}

[[maybe_unused]] static void make(uint32_t count)
{
    sack_t s = {};
    pack_t p = {};

    s.items.head = (bridge_items_t){ bridge_put(FIVE, sizeof(FIVE)), 5, 0,
        0 };
    s.points.head.count = 1;
    s.points.items[0] = (SACK_POINT){ 3, 4 };
    s.name = (bridge_text_t){ bridge_put("ab", 2), 2, 0, 0 };
    for (uint32_t i = 0; i < count; i++) {
        ids[i] = bridge_spawn();
        BRIDGE_ATTACH(ids[i], slot[0], s);
    }
    p.items.head = (bridge_items_t){ bridge_put(THREE, sizeof(THREE)), 3, 0,
        0 };
    BRIDGE_ATTACH(0, slot[1], p);
    packed = true;
}

#if defined(SACK_FORGE)

static void play(void)
{
    static const uint32_t SEVENS[5] = { 7, 7, 7, 7, 7 };
    sack_t s = {};
    uint32_t from = bridge_put(&ids[2], 8);
    uint32_t out = bridge_take_scratch(8);

    if (frame == 1)
        make(5);
    if (frame == 2) {
        s.items.head = (bridge_items_t){ bridge_put(THREE, sizeof(THREE)), 3,
            0, 0 };
        BRIDGE_ATTACH(ids[0], slot[0], s);
        resize(slot[0], ids[1], ITEMS, 12);
        (void)bridge_clone(BRIDGE_STATE(bridge_clone_t, 1, from, out));
        bridge_destroy(ids[3]);
    }
    if (frame == 3) {
        bridge_destroy(ids[2]);
        s.items.head = (bridge_items_t){ bridge_put(SEVENS, sizeof(SEVENS)),
            5, 0, 0 };
        BRIDGE_ATTACH(bridge_spawn(), slot[0], s);
    }
}

#elif defined(SACK_REFUSE)

static void play(void)
{
    bridge_resize_t z = { 20, slot[0], ids[0], ITEMS, 6 };

    if (frame == 1)
        make(1);
    if (frame == 2)
        resize(slot[0], 0, ITEMS, 6);
    if (frame == 3)
        bridge_resize(bridge_put(&z, sizeof(z)));
    if (frame == 4)
        resize(99, ids[0], ITEMS, 6);
}

#elif defined(SACK_QUEUE)

static void play(void)
{
    static const uint32_t MANY[200] = {};
    sack_t s = {};

    if (frame != 1)
        return;
    s.items.head = (bridge_items_t){ bridge_put(MANY, sizeof(MANY)), 200, 0,
        0 };
    BRIDGE_ATTACH(bridge_spawn(), slot[0], s);
}

#else

static void play(void)
{
    if (frame == 1)
        make(4);
    if (frame == 2) {
        resize(slot[0], ids[0], ITEMS, 12);
        resize(slot[0], ids[1], ITEMS, 2);
        resize(slot[0], ids[2], (uint32_t)offsetof(sack_t, name), 8);
        resize(slot[1], 0, (uint32_t)offsetof(pack_t, items), 4);
        bridge_destroy(ids[3]);
        resize(slot[0], ids[3], ITEMS, 6);
        resize(slot[0], (uint64_t)1 << 32 | 60000, ITEMS, 6);
    }
    if (frame == 3)
        resize(slot[0], ids[3], ITEMS, 6);
    if (frame == 4) {
        bridge_detach(0, slot[1]);
        packed = false;
    }
    if (frame == 5)
        make(0);
}

#endif

BRIDGE_EXPORT(fill) int fill(void)
{
    frame++;
    play();
    return (0);
}

static int declare(void)
{
    bridge_term_t t[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};
    bridge_term_t w[1] = {{ 0, BRIDGE_WRITE, BRIDGE_AND, 0 }};

    (void)BRIDGE_DECLARE(BRIDGE_STRUCT, "sack:point_t", point_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
#if defined(SACK_OTHER)
    (void)BRIDGE_DECLARE(BRIDGE_STRUCT, "sack:other_t", other_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
#endif
    slot[0] = BRIDGE_COMPONENT("sack:Sack", sack_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[1] = BRIDGE_COMPONENT("sack:Pack", pack_t, BRIDGE_DELETE,
        BRIDGE_SINGLETON);
    t[0].slot = slot[0];
    w[0].slot = slot[0];
    (void)BRIDGE_ADD_SYSTEM("fill", "update", nullptr, 0, slot, 2, nullptr,
        0);
    query[1] = BRIDGE_ADD_SYSTEM("forge", "update", w, 1, nullptr, 0,
        nullptr, 0);
    query[0] = BRIDGE_ADD_SYSTEM("show", "present", t, 1, nullptr, 0,
        nullptr, 0);
    t[0] = (bridge_term_t){ slot[1], BRIDGE_READ, BRIDGE_OPTIONAL, 0 };
    (void)BRIDGE_ADD_SYSTEM("peek", "present", t, 1, nullptr, 0, nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    frame = 0;
    forged = false;
    packed = false;
    heads[0] = 0;
    heads[1] = 0;
    for (uint32_t i = 0; i < 5; i++)
        ids[i] = 0;
    return (declare());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    frame = 100;
    forged = true;
    return (declare());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
