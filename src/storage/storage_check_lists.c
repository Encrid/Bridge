/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_list.h"
#include "storage_read.h"
#include "storage_value.h"

static uint64_t owner_at(const storage_t *r, const storage_type_t *type,
    uint32_t e)
{
    if (type->kept == BRIDGE_SINGLETON)
        return (0);
    return ((uint64_t)r->index[e].generation << 32 | e);
}

static bool is_block_fit(storage_t *r, const storage_type_t *type,
    uint32_t e, uint32_t k)
{
    const bridge_list_cell_t *cell = get_list_cell(r, type, e, k);
    heap_t *h = &r->w->heap;
    uint32_t i = heap_find(h, cell->at);
    heap_block_t *b = &h->blocks[i];

    if (i == h->count || b->at != cell->at || b->type != type->id
        || b->owner != owner_at(r, type, e) || b->pad
        || (uint64_t)cell->room * type->lists[k].item > b->len)
        return (false);
    b->pad = 1;
    return (true);
}

static bool is_cell_fit(storage_t *r, const storage_type_t *type,
    uint32_t e, uint32_t k)
{
    const bridge_list_cell_t *cell = get_list_cell(r, type, e, k);
    uint32_t value = r->index[e].table == DEAD ? 0 : get_value(r, e, type);

    if (!value)
        return (!cell->at && !cell->room);
    if (!cell->at)
        return (cell->room == type->lists[k].room);
    return (is_block_fit(r, type, e, k));
}

static bool is_type_fit(storage_t *r, const storage_type_t *type)
{
    uint32_t holders = type->kept == BRIDGE_SINGLETON ? 1 : r->high;
    bool fit = true;

    for (uint32_t e = 0; fit && e < holders; e++)
        for (uint32_t k = 0; fit && k < type->list_count; k++)
            fit = is_cell_fit(r, type, e, k);
    return (fit);
}

bool storage_check_lists(storage_t *r, image_in_t *in)
{
    heap_t *h = &r->w->heap;
    bool fit = true;
    bool owned = true;

    for (uint32_t id = 0; fit && id < r->type_room; id++)
        fit = !r->types[id] || !r->types[id]->list_count
            || is_type_fit(r, r->types[id]);
    for (uint32_t i = 0; i < h->count; i++) {
        owned &= (h->blocks[i].pad | (h->blocks[i].type & HEAP_DYING)) != 0;
        h->blocks[i].pad = 0;
    }
    return (image_check(in, fit, "a list of a value names no block of its "
        "own in the heap") && image_check(in, owned, "a block of the heap "
        "belongs to no list"));
}
