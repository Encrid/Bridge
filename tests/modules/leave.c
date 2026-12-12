/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#define HELD_FIELDS { uint32_t hp; uint32_t who; }
#define PACK_FIELDS { BRIDGE_LIST(uint32_t, 1) items; }

BRIDGE_SCHEMA_STRUCT_TYPE(held_t, HELD_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(held_t, HELD_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(pack_t, PACK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(pack_t, PACK_FIELDS);

#if defined(LEAVE_MANY)
    #define LEAVE_COUNT 40
#else
    #define LEAVE_COUNT 3
#endif

static const uint32_t THREE[3] = { 4, 5, 6 };
static uint32_t held;
static uint32_t pack;
static uint32_t ghost;
static uint32_t watcher;
static uint32_t frame;
static uint64_t ids[LEAVE_COUNT];

static void say_pack(uint32_t at)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "pack", acc_get_own_32(at + 20),
        acc_get_own_32(at + 16));
}

BRIDGE_EXPORT(gone) int gone(void)
{
    uint32_t trigger;
    uint32_t at;

    for (uint32_t i = 0; i < bridge_get_trigger_count(watcher); i++) {
        trigger = bridge_get_trigger(watcher, i);
        at = acc_get_own_32(trigger + 12);
        BRIDGE_LOG(BRIDGE_LOG_INFO, "events", bridge_get_trigger_events(
            trigger), at != 0);
        if (!at)
            continue;
        BRIDGE_LOG(BRIDGE_LOG_INFO, "gone", acc_get_own_32(at),
            acc_get_own_32(at + 8));
        if (acc_get_own_32(at) & 2)
            say_pack(at);
    }
    return (0);
}

static void make(void)
{
    pack_t p = { { { 0, 3 }, {} } };

    p.items.head.at = bridge_put(THREE, sizeof(THREE));
    for (uint32_t i = 0; i < LEAVE_COUNT; i++) {
        ids[i] = bridge_spawn();
        BRIDGE_ATTACH(ids[i], held, ((held_t){ 10 * (i + 1), i }));
    }
    BRIDGE_ATTACH(ids[0], pack, p);
}

static void take(void)
{
    bridge_detach(ids[0], held);
    for (uint32_t i = 1; i + 1 < LEAVE_COUNT; i++)
        bridge_destroy(ids[i]);
    bridge_attach(ids[LEAVE_COUNT - 1], ghost, BRIDGE_ZEROED);
}

BRIDGE_EXPORT(act) int act(void)
{
    frame++;
    if (frame == 1)
        make();
    if (frame == 2)
        take();
    return (0);
}

static int declare(void)
{
    uint32_t changed[3];
    bridge_term_t t[3] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 },
        { 0, BRIDGE_READ, BRIDGE_OPTIONAL, 0 },
        { 0, BRIDGE_READ, BRIDGE_NOT, 0 }};

    held = BRIDGE_COMPONENT("leave:Held", held_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    pack = BRIDGE_COMPONENT("leave:Pack", pack_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    ghost = BRIDGE_DECLARE_TAG("leave:Ghost", BRIDGE_DELETE, BRIDGE_TABLE);
    changed[0] = held;
    changed[1] = pack;
    changed[2] = ghost;
    t[0].slot = held;
    t[1].slot = pack;
    t[2].slot = ghost;
    (void)BRIDGE_ADD_SYSTEM("act", "update", nullptr, 0, changed, 3, nullptr,
        0);
    watcher = BRIDGE_OBSERVER("gone", BRIDGE_ON_ENTER | BRIDGE_ON_LEAVE, t, 3,
        nullptr, 0, nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    frame = 0;
    return (declare());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (declare());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
