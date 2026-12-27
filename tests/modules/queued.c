/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#define QBAG_FIELDS { BRIDGE_LIST(uint32_t, 2) items; \
    BRIDGE_LIST(uint32_t, 2) more; }
#define QMARK_FIELDS { uint32_t n; }
#define QWIDE_FIELDS { uint64_t a; uint64_t b; }

BRIDGE_SCHEMA_STRUCT_TYPE(qbag_t, QBAG_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(qbag_t, QBAG_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(qmark_t, QMARK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(qmark_t, QMARK_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(qwide_t, QWIDE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(qwide_t, QWIDE_FIELDS);

static const uint32_t FOUR[4] = { 1, 2, 3, 4 };
static uint32_t slot[6];
static uint64_t first;

/* What the first runs take from an entity. */
static struct {
    uint64_t lone;
    uint64_t bagged;
} due;

TEST_TURN(due);

BRIDGE_EXPORT(start) int start(void)
{
    qmark_t mark = { 1 };
    qwide_t wide = { 5, 6 };
    uint64_t id = bridge_spawn();

    BRIDGE_ATTACH(first, slot[3], wide);
    BRIDGE_ATTACH(id, slot[1], mark);
    BRIDGE_ATTACH(id, slot[5], mark);
    if (due.lone)
        bridge_detach(due.lone, slot[1]);
    due.lone = 0;
    return (0);
}

BRIDGE_EXPORT(react) int react(void)
{
    qbag_t bag = {};
    qbag_t near = { .items = { { 0, 1 }, { 9 } } };
    qmark_t hit = { 7 };
    const uint64_t two[2] = { first, first };
    uint32_t from = bridge_put(two, sizeof(two));
    uint32_t out = bridge_take_scratch(sizeof(two));

    bag.items.head = (bridge_items_t){ bridge_put(FOUR, sizeof(FOUR)), 4 };
    BRIDGE_ATTACH(first, slot[0], bag);
    BRIDGE_ATTACH(bridge_spawn(), slot[0], near);
    bridge_resize(BRIDGE_STATE(bridge_resize_t, slot[0], first,
        (uint32_t)offsetof(qbag_t, items), 6));
    (void)bridge_clone(BRIDGE_STATE(bridge_clone_t, 2, from, out));
    bridge_detach(first, slot[3]);
    bridge_send(slot[2], bridge_put(&hit, sizeof(hit)));
    if (due.bagged)
        bridge_detach(due.bagged, slot[0]);
    due.bagged = 0;
    return (0);
}

static int declare(void)
{
    bridge_term_t t[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};
    uint32_t writes[3];

    slot[5] = BRIDGE_COMPONENT("queued:Few", qmark_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    slot[0] = BRIDGE_COMPONENT("queued:Bag", qbag_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[1] = BRIDGE_COMPONENT("queued:Mark", qmark_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[2] = BRIDGE_COMPONENT("queued:Hit", qmark_t, BRIDGE_DELETE,
        BRIDGE_MESSAGE);
    slot[3] = BRIDGE_COMPONENT("queued:Wide", qwide_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[4] = BRIDGE_COMPONENT("seen:Seen", qmark_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    writes[0] = slot[1];
    writes[1] = slot[3];
    writes[2] = slot[5];
    (void)BRIDGE_ADD_SYSTEM("start", "update", nullptr, 0, writes, 3,
        nullptr, 0);
    writes[0] = slot[0];
    writes[1] = slot[2];
    writes[2] = slot[3];
    t[0].slot = slot[1];
    (void)BRIDGE_OBSERVER("react", BRIDGE_ON_ENTER, t, 1, writes, 3,
        nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    qbag_t bag = {};
    qmark_t mark = { 2 };

    first = bridge_spawn();
    due.lone = bridge_spawn();
    (void)declare();
    bag.items.head = (bridge_items_t){ bridge_put(FOUR, sizeof(FOUR)), 4 };
    BRIDGE_ATTACH(due.lone, slot[0], bag);
    BRIDGE_ATTACH(due.lone, slot[1], mark);
    due.bagged = due.lone;
    return (0);
}

BRIDGE_EXPORT(reload) int reload(void)
{
    first = bridge_spawn();
    return (declare());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
