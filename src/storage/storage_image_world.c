/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"

void storage_image_bits(image_out_t *o, const uint64_t *bits, uint32_t n)
{
    uint32_t words = (n + 63u) / 64u;
    uint64_t word;

    for (uint32_t i = 0; i < words; i++) {
        word = bits ? bits[i] : 0;
        if (i + 1u == words && n % 64u)
            word &= (1ull << (n % 64u)) - 1u;
        image_put_u64(o, word);
    }
}

void storage_image_world(const storage_t *r, image_out_t *o)
{
    const bridge_world_t *w = r->w;

    image_put_u32(o, w->barriers);
    image_put_u32(o, w->ticks);
    image_put_u32(o, w->end_asked);
    image_put_u32(o, w->again_asked);
    image_put_u32(o, w->turns);
    image_put_u32(o, w->range_count);
    for (uint32_t i = 0; i < w->range_count; i++)
        image_put_u32(o, w->ranges[i].low);
}

void storage_image_index(const storage_t *r, image_out_t *o)
{
    image_put_u32(o, r->high);
    image_put_u32(o, r->free_head);
    image_put(o, r->index, 12ull * r->high);
    image_put_zero(o, (8u - 12ull * r->high % 8u) % 8u);
    storage_image_bits(o, r->spare, r->high);
    storage_image_bits(o, r->husks, r->high);
}
