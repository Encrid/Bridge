/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

    #define MARK_FIELDS { int32_t n; }
    #define BOX_FIELDS { BRIDGE_LIST(uint32_t, 1) items; }

BRIDGE_SCHEMA_STRUCT_TYPE(mark_t, MARK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(mark_t, MARK_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(box_t, BOX_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(box_t, BOX_FIELDS);

#if defined(INSTANT_SHARED)
constexpr uint32_t EDIT_RUN = BRIDGE_RUN_SHARED;
#else
constexpr uint32_t EDIT_RUN = BRIDGE_RUN_EXCLUSIVE;
#endif

#if defined(INSTANT_WHOLE)
constexpr uint32_t SHORT = 0;
#else
constexpr uint32_t SHORT = 8;
#endif

constexpr uint32_t ITEMS = (uint32_t)offsetof(box_t, items);
constexpr uint32_t PATTERN = 0xABABABABu;

static uint32_t slot[3];
static uint32_t frame;
static uint64_t kept;
static uint64_t copy;

static uint32_t get_room(uint64_t id)
{
    uint64_t at = acc_get_location(id);

    if (at == UINT64_MAX)
        return (UINT32_MAX);
    return (acc_get_list(slot[1], (uint32_t)(at >> 32), (uint32_t)at,
        ITEMS).room);
}

static void tell_queue(void)
{
    uint32_t len = bridge_queued(BRIDGE_HEADER(scratch), 0);
    uint32_t out = bridge_take_scratch(len + 8);
    uint32_t at = 0;
    uint32_t kept_all = 1;

    for (uint32_t i = 0; i < len / 4; i++)
        acc_set_own_32(out + 4 * i, PATTERN);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "short", bridge_queued(out, len - SHORT),
        len);
    for (uint32_t i = 0; i < len / 4; i++)
        kept_all &= acc_get_own_32(out + 4 * i) == PATTERN;
    BRIDGE_LOG(BRIDGE_LOG_INFO, "untouched", kept_all, len);
    (void)bridge_queued(out, len);
    while (at < len) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "change", acc_get_own_32(out + at + 12),
            acc_get_own_32(out + at + 16));
        at += BRIDGE_CHANGE_BYTES(acc_get_own_32(out + at + 16));
    }
}

static void edit_all(void)
{
    uint64_t table = acc_get_location(kept) >> 32;
    uint32_t out = bridge_take_scratch(8);

    bridge_detach(kept, slot[0]);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "detach", acc_get_location(kept) >> 32 != table,
        frame);
    (void)bridge_clone(BRIDGE_STATE(bridge_clone_t, 1, bridge_put(&kept, 8),
        out));
    copy = acc_get_own_64(out);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "clone", acc_get_location(copy) != UINT64_MAX,
        frame);
    bridge_resize(BRIDGE_STATE(bridge_resize_t, slot[1], kept, ITEMS, 6));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "resize", get_room(kept), frame);
    bridge_send(slot[2], BRIDGE_ZEROED);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "send", bridge_queued(BRIDGE_HEADER(scratch),
        0), frame);
    if (bridge_queued(BRIDGE_HEADER(scratch), 0))
        tell_queue();
}

BRIDGE_EXPORT(edit) int edit(void)
{
    frame++;
    if (frame == 1) {
        kept = bridge_spawn();
        BRIDGE_ATTACH(kept, slot[0], ((mark_t){ 1 }));
        bridge_attach(kept, slot[1], BRIDGE_ZEROED);
    }
    if (frame == 2)
        edit_all();
    if (frame == 3) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "after", get_room(kept),
            acc_get_location(copy) != UINT64_MAX);
    }
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t term = { 0, BRIDGE_READ, BRIDGE_AND, 0 };

    frame = 0;
    slot[0] = BRIDGE_COMPONENT("instant:Mark", mark_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[1] = BRIDGE_COMPONENT("instant:Box", box_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    slot[2] = BRIDGE_DECLARE_TAG("instant:Ping", BRIDGE_DELETE,
        BRIDGE_MESSAGE);
    term.slot = slot[1];
    (void)BRIDGE_ADD_SYSTEM_RUN(BRIDGE_IDLE_RUN, EDIT_RUN, "edit", "update",
        &term, 1, slot, 3, nullptr, 0);
    return (0);
}
