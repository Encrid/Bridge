/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#define STALE_FIELDS { BRIDGE_LIST(uint32_t, 1) items; }

BRIDGE_SCHEMA_STRUCT_TYPE(stale_t, STALE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(stale_t, STALE_FIELDS);

#if defined(STALE_NONE)
static const bool THIRD = false;
#else
static const bool THIRD = true;
#endif

static const uint32_t FOUR[4] = { 1, 2, 3, 4 };
static const uint32_t NINE[4] = { 9, 9, 9, 9 };
static uint32_t slot;
static uint32_t query;
static uint32_t frame;
static uint64_t ids[2];

static void attach_four(uint64_t id, const uint32_t *items)
{
    stale_t t = {};

    t.items.head = (bridge_items_t){ bridge_put(items, 16), 4 };
    BRIDGE_ATTACH(id, slot, t);
}

BRIDGE_EXPORT(fill) int fill(void)
{
    stale_t one = { .items = { { 0, 1 }, { 5 } } };

    frame++;
    if (frame == 1) {
        ids[0] = bridge_spawn();
        ids[1] = bridge_spawn();
        attach_four(ids[0], FOUR);
    }
    if (frame == 2)
        bridge_detach(ids[0], slot);
    if (frame == 3)
        attach_four(ids[1], FOUR);
    if (frame == 4)
        BRIDGE_ATTACH(ids[0], slot, one);
    if (frame == 5 && THIRD)
        attach_four(bridge_spawn(), NINE);
    return (0);
}

static void say_row(uint32_t table, uint32_t row)
{
    acc_list_t items = acc_get_list(slot, table, row,
        (uint32_t)offsetof(stale_t, items));
    uint32_t sum = 0;

    for (uint32_t i = 0; i < items.count; i++)
        sum += acc_get_item_32(&items, i);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "list", items.count, sum);
}

BRIDGE_EXPORT(show) int show(void)
{
    uint32_t span;

    if (frame != 5)
        return (0);
    for (uint32_t s = 0; s < bridge_get_span_count(query); s++) {
        span = bridge_get_span(query, s);
        for (uint32_t r = 0; r < bridge_get_rows(span); r++)
            say_row(bridge_get_span_table(span), r);
    }
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t t[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

    frame = 0;
    slot = BRIDGE_COMPONENT("stale:T", stale_t, BRIDGE_DELETE, BRIDGE_TABLE);
    t[0].slot = slot;
    (void)BRIDGE_ADD_SYSTEM("fill", "update", nullptr, 0, &slot, 1, nullptr,
        0);
    query = BRIDGE_ADD_SYSTEM("show", "present", t, 1, nullptr, 0, nullptr,
        0);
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
