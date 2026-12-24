/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "heap.h"

bool heap_make(heap_t *h, uint32_t base, uint32_t len)
{
    uint32_t most = len / HEAP_STEP;

    *h = (heap_t){};
    h->space.len = len;
    h->base = base;
    h->room = most;
    if (!len)
        return (true);
    h->blocks = malloc((size_t)most * sizeof(*h->blocks));
    if (h->blocks && region_make_room(&h->space, most + 1))
        return (true);
    heap_free(h);
    return (false);
}

void heap_free(heap_t *h)
{
    free(h->blocks);
    free(h->space.gaps);
    *h = (heap_t){};
}

uint32_t heap_find(const heap_t *h, uint32_t at)
{
    uint32_t low = 0;
    uint32_t high = h->count;
    uint32_t mid;

    while (low < high) {
        mid = low + (high - low) / 2;
        if (h->blocks[mid].at < at)
            low = mid + 1;
        else
            high = mid;
    }
    return (low);
}

uint32_t heap_take(heap_t *h, uint32_t len, heap_owner_t who)
{
    uint32_t want = (len + HEAP_STEP - 1) & ~(HEAP_STEP - 1);
    uint32_t at;
    uint32_t i;

    if (!region_take(&h->space, want, &at))
        return (0);
    at += h->base;
    i = heap_find(h, at);
    memmove(&h->blocks[i + 1], &h->blocks[i],
        (h->count - i) * sizeof(*h->blocks));
    h->blocks[i] = (heap_block_t){ at, want, who.owner, who.type, 0 };
    h->count++;
    h->edits++;
    return (at);
}

void heap_give_back(heap_t *h, uint32_t type)
{
    const heap_block_t *b;
    uint32_t kept = 0;

    for (uint32_t i = 0; i < h->count; i++) {
        b = &h->blocks[i];
        if (b->type == type)
            region_give(&h->space, b->at - h->base, b->len);
        else
            h->blocks[kept++] = *b;
    }
    h->edits += h->count != kept;
    h->count = kept;
}
