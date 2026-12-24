/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"
#include "storage_stamp.h"

void storage_image_bits(image_out_t *o, const uint64_t *bits, uint32_t first,
    uint32_t n)
{
    uint32_t words = (n + 63u) / 64u;
    uint64_t word;

    for (uint32_t i = 0; i < words; i++) {
        word = bits ? bits[first / 64u + i] : 0;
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
    if (o->delta && storage_delta_index(r, o))
        return;
    if (!o->delta) {
        image_put_u32(o, r->high);
        image_put_u32(o, r->free_head);
    }
    image_put(o, r->index, 12ull * r->high);
    image_put_zero(o, (8u - 12ull * r->high % 8u) % 8u);
    storage_image_bits(o, r->spare, 0, r->high);
    storage_image_bits(o, r->husks, 0, r->high);
}

uint64_t storage_sum_image(const storage_t *r)
{
    image_out_t o = { .hash = IMAGE_BASIS, .hashing = true };

    storage_image_sections(r, &o);
    return (o.hash);
}

void storage_follow(storage_t *r)
{
    uint32_t pages = r->w->entities / STAMP_PAGE + 1u;

    r->following = true;
    r->follows_sum = r->delta_summed ? r->delta_sum : storage_sum_image(r);
    r->delta_summed = false;
    for (uint32_t p = 0; r->page_stamps && p < pages; p++) {
        r->page_stamps[p] = r->w->ticks - 1u;
        r->head_stamps[p] = r->w->ticks - 1u;
    }
    for (uint32_t e = 0; r->ref_stamps && e <= r->w->references; e++)
        r->ref_stamps[e] = r->w->ticks - 1u;
}
