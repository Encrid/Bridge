/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_inside.h"

static uint32_t count_range(const storage_t *r, const id_range_t *g,
    uint32_t most)
{
    uint32_t count = 0;
    uint32_t i = g->low * 64u > g->first ? g->low * 64u : g->first;

    while (i < g->end && count < most) {
        count += (uint32_t)(r->spare[i / 64] >> i % 64 & 1u);
        i++;
    }
    return (count);
}

uint32_t storage_count_free(const storage_t *r, uint32_t range, uint32_t most)
{
    uint32_t index = r->free_head;
    uint32_t count = 0;
    uint32_t left = r->w->entities - r->high;

    if (range)
        return (count_range(r, &r->w->ranges[range - 1], most));
    while (index && count < most) {
        count++;
        index = r->index[index].row;
    }
    return (left < most - count ? count + left : most);
}
