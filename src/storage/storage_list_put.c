/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_bytes.h"
#include "storage_list.h"
#include "storage_value.h"

uint32_t storage_place_items(const list_at_t *at, const storage_list_t *l,
    const uint8_t *from, uint32_t count)
{
    uint8_t *shared = at->r->w->shared;
    uint32_t bytes = count * l->item;
    bridge_items_t head = { 0, count, l->room, 0 };

    if (count > l->room) {
        head.at = heap_take(&at->r->w->heap, bytes, at->who);
        head.room = count;
    }
    if (count > l->room && !head.at)
        head = (bridge_items_t){ 0, 0, l->room, 0 };
    if (head.count && head.at)
        memmove(shared + head.at, from, bytes);
    else if (head.count)
        memmove(shared + at->value + l->at + ITEMS, from, bytes);
    write_head(at->r, at->value, l, head);
    return (count && !head.count);
}

uint32_t storage_put_lists(const list_at_t *at, const storage_type_t *type,
    const uint8_t *queued)
{
    uint8_t *row = at->r->w->shared + at->value;
    const storage_list_t *l;
    bridge_items_t head;
    uint32_t failed = 0;

    for (uint32_t k = 0; k < type->list_count; k++) {
        l = &type->lists[k];
        head = read_head(at->r, at->value, l);
        failed += storage_place_items(at, l, head.at ? queued + head.at
            : row + l->at + ITEMS, head.count);
    }
    return (failed);
}

uint32_t storage_put_value(storage_t *r, const change_t *ch,
    const uint8_t *value, uint32_t to)
{
    const storage_type_t *type = ch->c->type;
    list_at_t at = { r, to, owner_of(ch->id, type) };

    storage_doom_lists(r, ch->id, type, to);
    copy_bytes(r->w->shared + to, value, type->size);
    return (storage_put_lists(&at, type, value));
}

uint32_t storage_copy_lists(storage_t *r, uint64_t from, uint32_t to,
    const storage_type_t *type)
{
    uint32_t value = get_value(r, to, type);
    list_at_t at = { r, value, owner_of(id_of(r, to), type) };
    const storage_list_t *l;
    bridge_items_t head;
    uint32_t have;
    uint32_t failed = 0;

    for (uint32_t k = 0; k < type->list_count; k++) {
        l = &type->lists[k];
        head = read_head(r, value, l);
        if (!head.at)
            continue;
        have = heap_room(&r->w->heap, head.at, owner_of(from, type)) / l->item;
        failed += storage_place_items(&at, l, r->w->shared + head.at,
            head.count < have ? head.count : have);
    }
    return (failed);
}
