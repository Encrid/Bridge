/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bridge_claim.h"
#include "storage_marks.h"
#include "storage_space_marks.h"

static heap_mark_t *make_heap_mark(uint32_t count)
{
    uint64_t head = mark_align(sizeof(heap_mark_t));
    uint64_t list = mark_align((uint64_t)count * sizeof(heap_block_t));
    heap_mark_t *c = malloc((size_t)(head + list + 2u * mark_align(4ull
        * count)));

    if (!c)
        return (nullptr);
    *c = (heap_mark_t){ .count = count };
    c->blocks = (heap_block_t *)(void *)((uint8_t *)c + head);
    c->ticks = (uint32_t *)(void *)((uint8_t *)c->blocks + list);
    c->gaps = c->ticks + mark_align(4ull * count) / 4u;
    return (c);
}

static void walk_blocks(const storage_t *r, heap_mark_t *now,
    const heap_mark_t *old, uint32_t tick)
{
    const heap_block_t *b;
    uint32_t j = 0;
    bool dropped;
    bool same;

    for (uint32_t i = 0; i < now->count; i++) {
        b = &r->w->heap.blocks[i];
        now->blocks[i] = *b;
        for (dropped = false; old && j < old->count
            && old->blocks[j].at < b->at; dropped = true)
            j++;
        same = old && j < old->count && is_same_block(&old->blocks[j], b);
        now->ticks[i] = same ? old->ticks[j] : tick;
        now->gaps[i] = same && !dropped ? old->gaps[j] : tick;
        j += old && j < old->count && old->blocks[j].at == b->at;
        if (!same)
            memcpy(r->heap_copy + (b->at - r->w->heap.base),
                r->w->shared + b->at, b->len);
    }
    now->tail = old && j == old->count ? old->tail : tick;
}

static void compare_items(const storage_t *r, heap_mark_t *c, uint32_t tick)
{
    const heap_block_t *b;
    uint8_t *copy;
    uint32_t type;

    BRIDGE_CLAIM(holds_blocks(c, r));
    if (!is_since(r->item_stamps[r->type_room], r->marked))
        return;
    for (uint32_t i = 0; i < c->count; i++) {
        b = &c->blocks[i];
        type = b->type & ~HEAP_DYING;
        if (c->ticks[i] == tick || !is_since(r->item_stamps[type], r->marked))
            continue;
        copy = r->heap_copy + (b->at - r->w->heap.base);
        if (memcmp(copy, r->w->shared + b->at, b->len)) {
            memcpy(copy, r->w->shared + b->at, b->len);
            c->ticks[i] = tick;
        }
    }
}

void storage_drop_space_marks(storage_t *r)
{
    free(r->heap_mark);
    free(r->heap_copy);
    free(r->share_mark);
    r->heap_mark = nullptr;
    r->heap_copy = nullptr;
    r->share_mark = nullptr;
}

bool storage_mark_heap(storage_t *r, uint32_t tick)
{
    const heap_t *h = &r->w->heap;
    heap_mark_t *old = r->heap_mark;
    heap_mark_t *now = old;

    if (!r->heap_copy)
        r->heap_copy = malloc((size_t)h->space.len + 1u);
    if (!old || old->edits != h->edits)
        now = r->heap_copy ? make_heap_mark(h->count) : nullptr;
    if (!now)
        return (false);
    if (now != old) {
        walk_blocks(r, now, old, tick);
        now->edits = h->edits;
        now->born = old ? old->born : tick;
        free(old);
        r->heap_mark = now;
    }
    compare_items(r, now, tick);
    return (true);
}
