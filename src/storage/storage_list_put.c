/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_bytes.h"
#include "storage_list.h"
#include "storage_value.h"

void storage_clear_rest(const list_at_t *at, uint32_t block, uint32_t used,
    uint32_t len)
{
    uint32_t end = (len + HEAP_STEP - 1) & ~(HEAP_STEP - 1);

    memset(at->r->w->shared + block + used, 0, end - used);
}

uint32_t storage_place_items(const list_at_t *at, const storage_list_t *l,
    const uint8_t *from, uint32_t count)
{
    uint8_t *shared = at->r->w->shared;
    uint32_t bytes = count * l->item;
    list_head_t head = { 0, count, l->room };

    if (count > l->room) {
        head.at = heap_take(&at->r->w->heap, bytes, at->who);
        head.room = count;
    }
    if (count > l->room && !head.at)
        head = (list_head_t){ 0, 0, l->room };
    if (head.count && head.at)
        memmove(shared + head.at, from, bytes);
    else if (head.count)
        memmove(shared + at->value + l->at + ITEMS, from, bytes);
    if ((head.at != 0) & !BRIDGE_CUT(list_gaps))
        storage_clear_rest(at, head.at, bytes, bytes);
    write_head(at, l, head);
    return (count && !head.count);
}

uint32_t storage_put_lists(const list_at_t *at, const storage_type_t *type,
    const uint8_t *queued)
{
    uint8_t *row = at->r->w->shared + at->value;
    const storage_list_t *l;
    bridge_items_t given;
    uint32_t failed = 0;

    for (uint32_t k = 0; k < type->list_count; k++) {
        l = &type->lists[k];
        memcpy(&given, queued + l->at, sizeof(given));
        failed += storage_place_items(at, l, given.at ? queued + given.at
            : row + l->at + ITEMS, given.count);
    }
    stamp_items(at->r, type->id, at->r->w->ticks);
    return (failed);
}

uint32_t storage_put_value(storage_t *r, const change_t *ch,
    const uint8_t *value, uint32_t to)
{
    const storage_type_t *type = ch->c->type;
    list_at_t at = { r, to, owner_of(ch->id, type) };

    storage_doom_lists(r, ch->id, type);
    copy_bytes(r->w->shared + to, value, type->size);
    return (storage_put_lists(&at, type, value));
}

uint32_t storage_copy_lists(storage_t *r, uint64_t from, uint32_t to,
    const storage_type_t *type)
{
    uint32_t value = get_value(r, to, type);
    list_at_t at = { r, value, owner_of(id_of(r, to), type) };
    list_at_t was = { r, value, owner_of(from, type) };
    const uint8_t *items;
    list_head_t head;
    uint32_t failed = 0;

    for (uint32_t k = 0; k < type->list_count; k++) {
        head = read_head(&was, &type->lists[k]);
        items = r->w->shared + value + type->lists[k].at + ITEMS;
        if (head.at) {
            items = r->w->shared + head.at;
            head.room = heap_room(&r->w->heap, head.at)
                / type->lists[k].item;
        }
        failed += storage_place_items(&at, &type->lists[k], items,
            head.count < head.room ? head.count : head.room);
    }
    stamp_items(r, type->id, r->w->ticks);
    return (failed);
}
