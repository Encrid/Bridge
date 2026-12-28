/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_inside.h"

static uint32_t count_spare(const storage_t *r, uint32_t from, uint32_t end,
    uint32_t most)
{
    uint32_t count = 0;
    uint32_t i = from;

    while (i < end && count < most) {
        count += (uint32_t)(r->spare[i / 64] >> i % 64 & 1u);
        i++;
    }
    return (count);
}

static uint32_t get_low(const id_range_t *g)
{
    uint64_t low = g->low * 64ull;

    if (low < g->first)
        return (g->first);
    return (low < g->end ? (uint32_t)low : g->end);
}

bool storage_skips_free(const storage_t *r)
{
    const bridge_world_t *w = r->w;
    uint32_t skipped = 0;

    for (uint32_t i = 0; i < w->range_count; i++)
        skipped += count_spare(r, w->ranges[i].first, get_low(&w->ranges[i]),
            1);
    return (skipped > 0 && !BRIDGE_CUT(low_passes));
}

uint32_t storage_count_free(const storage_t *r, uint32_t range, uint32_t most)
{
    uint32_t index = r->free_head;
    uint32_t count = 0;
    uint32_t left = r->w->entities - r->high;

    if (range)
        return (count_spare(r, get_low(&r->w->ranges[range - 1]),
            r->w->ranges[range - 1].end, most));
    while (index && count < most) {
        count++;
        index = r->index[index].row;
    }
    return (left < most - count ? count + left : most);
}
