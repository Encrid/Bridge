/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#if defined(BAG_ROOM)
    #define BAG_ITEMS BRIDGE_LIST(uint32_t, 4) items;
#else
    #define BAG_ITEMS BRIDGE_LIST(uint32_t, 2) items;
#endif
#if defined(BAG_DROP)
    #define BAG_NAME title
#else
    #define BAG_NAME name
#endif
    #define BAG_FIELDS { BAG_ITEMS bridge_text_t BAG_NAME; }

BRIDGE_SCHEMA_STRUCT_TYPE(bag_t, BAG_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(bag_t, BAG_FIELDS);

#if defined(BAG_NESTED) && defined(BAG_REF)
    #define INNER_FIELDS { bridge_ref_clear_t who; }
#elif defined(BAG_NESTED) && defined(BAG_PLAIN)
    #define INNER_FIELDS { uint64_t who; }
#elif defined(BAG_NESTED)
    #define INNER_FIELDS { bridge_text_t word; }
#endif
#if defined(BAG_NESTED)
    #define DEEP_FIELDS { BRIDGE_LIST(inner_t, 1) inner; }

BRIDGE_SCHEMA_STRUCT_TYPE(inner_t, INNER_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(inner_t, INNER_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(deep_t, DEEP_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(deep_t, DEEP_FIELDS);
#endif

static const uint32_t FIVE[5] = { 1, 2, 3, 4, 5 };
static const uint32_t THREE[3] = { 9, 9, 9 };
static uint32_t slot;
static uint32_t query;
static uint32_t frame;
static uint64_t ids[3];

static void say_row(uint32_t table, uint32_t row)
{
    acc_list_t items = acc_get_list(slot, table, row,
        (uint32_t)offsetof(bag_t, items));
    acc_list_t name = acc_get_list(slot, table, row,
        (uint32_t)offsetof(bag_t, BAG_NAME));
    uint32_t sum = 0;
    char text[8] = "name ";

    for (uint32_t i = 0; i < items.count; i++)
        sum += acc_get_item_32(&items, i);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "bag", items.count, sum);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "room", items.room,
        items.items >= BRIDGE_HEADER(heap_lo)
        && items.items < BRIDGE_HEADER(heap_hi));
    if (!name.count || name.count > 3)
        return;
    acc_copy_from_shared(text + 5, name.items, name.count);
    bridge_log(BRIDGE_LOG_INFO, &(bridge_line_t){ text, 5 + name.count, 0,
        0 });
}

BRIDGE_EXPORT(show) int show(void)
{
    for (uint32_t s = 0; s < bridge_get_span_count(query); s++) {
        uint32_t span = bridge_get_span(query, s);

        for (uint32_t r = 0; r < bridge_get_rows(span); r++)
            say_row(bridge_get_span_table(span), r);
    }
    return (0);
}

static void make(void)
{
    bag_t a = { { { 0, 2 }, { 7, 9 } }, { 0, 2 } };
    bag_t b = { { { 0, 5 }, {} }, {} };

#if defined(BAG_OVER)
    a.items.head.count = 3;
#endif
    a.BAG_NAME.at = bridge_put("ab", 2);
    b.items.head.at = bridge_put(FIVE, sizeof(FIVE));
#if defined(BAG_OUTSIDE)
    b.items.head.at = 8;
#endif
    ids[0] = bridge_spawn();
    ids[1] = bridge_spawn();
    BRIDGE_ATTACH(ids[0], slot, a);
    BRIDGE_ATTACH(ids[1], slot, b);
}

static void grow(void)
{
    uint32_t from = bridge_put(&ids[1], 8);
    uint32_t out = bridge_take_scratch(8);
    uint32_t field = (uint32_t)offsetof(bag_t, items);
    uint32_t room = 6;

#if defined(BAG_FIELD)
    field = (uint32_t)offsetof(bag_t, BAG_NAME) + 4;
#elif defined(BAG_HUGE)
    room = 1u << 20;
#endif
    bridge_resize(BRIDGE_STATE(bridge_resize_t, slot, ids[0], field, room));
#if defined(BAG_ALONE)
    return;
#endif
    if (bridge_clone(BRIDGE_STATE(bridge_clone_t, 1, from, out)) == 1)
        ids[2] = acc_get_own_64(out);
}

BRIDGE_EXPORT(fill) int fill(void)
{
    bag_t b = { { { 0, 3 }, {} }, {} };

    frame++;
#if defined(BAG_ALONE)
    if (frame > 2)
        return (0);
#endif
    if (frame == 1)
        make();
    if (frame == 2)
        grow();
    if (frame == 3) {
        b.items.head.at = bridge_put(THREE, sizeof(THREE));
        BRIDGE_ATTACH(ids[1], slot, b);
    }
    if (frame == 4) {
        if (ids[2])
            bridge_detach(ids[2], slot);
        bridge_destroy(ids[0]);
    }
    if (frame == 5) {
        b.items.head = (bridge_items_t){ bridge_put(FIVE, sizeof(FIVE)), 5 };
        BRIDGE_ATTACH(bridge_spawn(), slot, b);
    }
    return (0);
}

static int declare(void)
{
    bridge_term_t t[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

#if defined(BAG_NESTED)
    (void)BRIDGE_DECLARE(BRIDGE_STRUCT, "bag:inner_t", inner_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    (void)BRIDGE_COMPONENT("bag:Deep", deep_t, BRIDGE_DELETE, BRIDGE_TABLE);
#endif
    slot = BRIDGE_COMPONENT("bag:Bag", bag_t, BRIDGE_DELETE, BRIDGE_TABLE);
    t[0].slot = slot;
    (void)BRIDGE_ADD_SYSTEM("fill", "update", nullptr, 0, &slot, 1, nullptr,
        0);
    query = BRIDGE_ADD_SYSTEM("show", "present", t, 1, nullptr, 0, nullptr,
        0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    frame = 0;
    return (declare());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    frame = 100;
    return (declare());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
