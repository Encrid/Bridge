/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_list.h"
#include "storage_stamp.h"
#include "storage_tell.h"
#include "storage_value.h"

#if defined(BRIDGE_CUT_RESIZE_FREED) && !defined(BRIDGE_TEST_BUILD)
    #error BRIDGE_CUT_* is for the test build of Bridge only
#endif
#ifdef BRIDGE_CUT_RESIZE_FREED
constexpr bool ALIVE = false;
#else
constexpr bool ALIVE = true;
#endif

bool storage_resize_gone(const storage_t *r, uint64_t id,
    enum bridge_storage kept)
{
    uint32_t index = (uint32_t)id;
    uint8_t folded = index < r->high ? r->folded[index] : 0;

    if (folded & (DESTROYED | DROPPED))
        return (true);
    return (kept != BRIDGE_SINGLETON && ALIVE && !is_alive(r, id));
}

static uint32_t find_resized(const storage_t *r, const change_t *ch)
{
    if (storage_resize_gone(r, ch->id, ch->c->type->kept))
        return (0);
    return (get_value(r, (uint32_t)ch->id, ch->c->type));
}

static uint32_t count_held(const storage_t *r, const storage_list_t *l,
    list_head_t head)
{
    uint32_t have = l->room;

    if (head.at)
        have = heap_room(&r->w->heap, head.at) / l->item;
    return (head.count < have ? head.count : have);
}

static uint32_t move_items(const list_at_t *at, const storage_list_t *l,
    list_head_t head, uint32_t room)
{
    storage_t *r = at->r;
    uint8_t *shared = r->w->shared;
    uint32_t keep = count_held(r, l, head);
    uint32_t block = 0;
    const uint8_t *from = shared + (head.at ? head.at
        : at->value + l->at + ITEMS);

    keep = keep < room ? keep : room;
    if (room > l->room)
        block = heap_take(&r->w->heap, room * l->item, at->who);
    if (room > l->room && !block)
        return (1);
    memmove(shared + (block ? block : at->value + l->at + ITEMS), from,
        (size_t)keep * l->item);
    if (head.at)
        heap_doom(&r->w->heap, head.at);
    write_head(at, l, (list_head_t){ block, keep, block ? room : l->room });
    return (0);
}

uint32_t storage_resize(storage_t *r, const change_t *ch,
    const uint8_t *asked)
{
    const storage_type_t *type = ch->c->type;
    list_at_t at = { r, find_resized(r, ch), owner_of(ch->id, type) };
    uint32_t pair[2];
    const storage_list_t *l;

    memcpy(pair, asked, sizeof(pair));
    l = storage_find_list(type, pair[0]);
    if (!at.value)
        return (0);
    if (type->kept != BRIDGE_SINGLETON)
        stamp_type(r, r->index[(uint32_t)ch->id].table, type, r->w->ticks);
    stamp_items(r, type->id, r->w->ticks);
    return (move_items(&at, l, read_head(&at, l), pair[1]));
}
