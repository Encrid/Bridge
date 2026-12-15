/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bits.h"
#include "storage_stamp.h"

static void link_common(storage_t *r, uint32_t top)
{
    uint32_t index = top;

    while (index > 1) {
        index--;
        r->index[index] = (bridge_entity_t){ DEAD, 0, 1 };
        if (!bits_has(r->ranged, index)) {
            r->index[index].row = r->free_head;
            r->free_head = index;
        }
    }
    r->high = top;
}

bool storage_make_ranges(storage_t *r)
{
    const bridge_world_t *w = r->w;
    const id_range_t *g;

    if (!w->range_count)
        return (true);
    r->ranged = calloc(r->bit_words, 8);
    r->spare = calloc(r->bit_words, 8);
    if (!r->ranged || !r->spare)
        return (false);
    for (uint32_t k = 0; k < w->range_count; k++) {
        g = &w->ranges[k];
        for (uint32_t i = g->first; i < g->end; i++)
            bits_set(r->ranged, i);
    }
    bits_or(r->spare, r->ranged, r->bit_words);
    link_common(r, w->ranges[w->range_count - 1].end);
    return (true);
}

uint32_t storage_take_ranged(storage_t *r, uint32_t place)
{
    id_range_t *g = &r->w->ranges[place];
    uint32_t last = (g->end - 1) / 64;
    uint64_t low;
    uint64_t high;
    uint64_t bits;

    while (g->low <= last) {
        low = g->low == g->first / 64 ? ~0ull << g->first % 64 : ~0ull;
        high = g->low == last && g->end % 64 ? (1ull << g->end % 64) - 1
            : ~0ull;
        bits = r->spare[g->low] & low & high;
        if (bits) {
            bits = g->low * 64ull + (uint64_t)__builtin_ctzll(bits);
            bits_clear(r->spare, (uint32_t)bits);
            stamp_page(r, (uint32_t)bits);
            return ((uint32_t)bits);
        }
        g->low++;
    }
    return (0);
}

void storage_free_ranged(storage_t *r, uint32_t index)
{
    id_range_t *ranges = r->w->ranges;
    uint32_t lo = 0;
    uint32_t hi = r->w->range_count;
    uint32_t mid;

    while (hi - lo > 1) {
        mid = lo + (hi - lo) / 2;
        if (ranges[mid].first <= index)
            lo = mid;
        else
            hi = mid;
    }
    bits_set(r->spare, index);
    stamp_page(r, index);
    if (ranges[lo].low > index / 64)
        ranges[lo].low = index / 64;
}

void storage_drop_ranges(storage_t *r)
{
    free(r->ranged);
    free(r->spare);
}
