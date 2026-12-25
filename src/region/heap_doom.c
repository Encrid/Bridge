/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "heap.h"

uint32_t heap_room(const heap_t *h, uint32_t at)
{
    return (h->blocks[heap_find(h, at)].len);
}

void heap_doom(heap_t *h, uint32_t at)
{
    uint32_t i = heap_find(h, at);

    h->blocks[i].type |= HEAP_DYING;
    h->dying++;
    h->edits++;
}

void heap_settle(heap_t *h)
{
    heap_block_t *b;
    uint32_t kept = 0;

    for (uint32_t i = 0; h->dying && i < h->count; i++) {
        b = &h->blocks[i];
        if (b->type & HEAP_DYING)
            region_give(&h->space, b->at - h->base, b->len);
        else
            h->blocks[kept++] = *b;
    }
    if (h->dying)
        h->count = kept;
    h->edits += h->dying != 0;
    h->dying = 0;
}

void heap_doom_type(heap_t *h, uint32_t type)
{
    h->edits++;
    for (uint32_t i = 0; i < h->count; i++) {
        if (h->blocks[i].type == type) {
            h->blocks[i].type |= HEAP_DYING;
            h->dying++;
        }
    }
}

void heap_rekey(heap_t *h, uint32_t from, uint32_t to)
{
    h->edits++;
    for (uint32_t i = 0; i < h->count; i++) {
        if (h->blocks[i].type == from)
            h->blocks[i].type = to;
    }
}
