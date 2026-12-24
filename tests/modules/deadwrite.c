/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#define DEAD_FIELDS { BRIDGE_LIST(uint32_t, 1) items; }

#define MARK_FIELDS { uint32_t x; }

BRIDGE_SCHEMA_STRUCT_TYPE(dead_t, DEAD_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(dead_t, DEAD_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(mark_t, MARK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(mark_t, MARK_FIELDS);

#if defined(DEADWRITE_NONE) || defined(DEADWRITE_DROP) \
    || defined(DEADWRITE_LATE)
static const bool STRAY = false;
#else
static const bool STRAY = true;
#endif
#if defined(DEADWRITE_DROP)
static const bool DROP = true;
#else
static const bool DROP = false;
#endif

#if defined(DEADWRITE_LATE)
static const bool LATE = true;
#else
static const bool LATE = false;
#endif

static const uint32_t FOUR[4] = { 1, 2, 3, 4 };
static const uint64_t FAR = (1ull << 32) | 50000u;
static uint32_t slot;
static uint32_t slots[2];
static uint32_t frame;
static uint64_t ids[2];

static void attach_four(uint64_t id)
{
    dead_t t = {};

    t.items.head = (bridge_items_t){ bridge_put(FOUR, 16), 4 };
    BRIDGE_ATTACH(id, slot, t);
}

static void resize(uint64_t id, uint32_t room)
{
    bridge_resize(BRIDGE_STATE(bridge_resize_t, slot, id,
        (uint32_t)offsetof(dead_t, items), room));
}

/*
** With no room for the table of Dead and Mark, the barrier leaves ids[0] as
** it was: both the attach and the resize count in the record of tables.
*/
static int drop(void)
{
    mark_t k = { 1 };

    if (frame != 3)
        return (0);
    BRIDGE_ATTACH(ids[0], slots[1], k);
    resize(ids[0], 5);
    return (0);
}

/* The barrier destroys the entity before it applies the resize. */
static int late(void)
{
    if (frame == 3) {
        bridge_destroy(ids[0]);
        resize(ids[0], 6);
    }
    return (0);
}

/* Resizes a list of an entity that is dead already. */
BRIDGE_EXPORT(heard) int heard(void)
{
    if (LATE)
        resize(ids[1], 6);
    return (0);
}

BRIDGE_EXPORT(fill) int fill(void)
{
    frame++;
    if (frame == 1) {
        ids[0] = bridge_spawn();
        ids[1] = bridge_spawn();
        attach_four(ids[0]);
        attach_four(ids[1]);
        return (0);
    }
    if (frame == 2) {
        bridge_destroy(ids[1]);
        return (0);
    }
    if (DROP)
        return (drop());
    if (LATE)
        return (late());
    resize(ids[0], 2u + frame % 3u);
    if (!STRAY)
        return (0);
    attach_four(ids[1]);
    resize(ids[1], 6);
    resize(ids[1] + (1ull << 32), 6);
    attach_four(FAR);
    resize(FAR, 6);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t term = { 0, BRIDGE_READ, BRIDGE_AND, 0 };

    frame = 0;
    slot = BRIDGE_COMPONENT("deadwrite:Dead", dead_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slots[0] = slot;
    slots[1] = BRIDGE_COMPONENT("deadwrite:Mark", mark_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    (void)BRIDGE_ADD_SYSTEM("fill", "update", nullptr, 0, slots, 2, nullptr,
        0);
    term.slot = slots[1];
    (void)BRIDGE_OBSERVER("heard", BRIDGE_ON_ENTER, &term, 1, slots, 1,
        nullptr, 0);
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
