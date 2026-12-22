/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#define DEAD_FIELDS { BRIDGE_LIST(uint32_t, 1) items; }

BRIDGE_SCHEMA_STRUCT_TYPE(dead_t, DEAD_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(dead_t, DEAD_FIELDS);

#if defined(DEADWRITE_NONE)
static const bool STRAY = false;
#else
static const bool STRAY = true;
#endif

static const uint32_t FOUR[4] = { 1, 2, 3, 4 };
static const uint64_t FAR = (1ull << 32) | 50000u;
static uint32_t slot;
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
    resize(ids[0], 2u + frame % 3u);
    if (!STRAY)
        return (0);
    attach_four(ids[1]);
    resize(ids[1], 6);
    attach_four(FAR);
    resize(FAR, 6);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    frame = 0;
    slot = BRIDGE_COMPONENT("deadwrite:Dead", dead_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    (void)BRIDGE_ADD_SYSTEM("fill", "update", nullptr, 0, &slot, 1, nullptr,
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
