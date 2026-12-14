/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_read.h"

static void set_world(bridge_world_t *w, const uint32_t *v)
{
    w->barriers = v[0];
    w->ticks = v[1];
    w->end_asked = v[2];
    w->again_asked = v[3];
    w->turns = v[4];
}

void storage_restore_world(storage_t *r, image_in_t *in)
{
    bridge_world_t *w = r->w;
    uint32_t v[5];
    uint32_t low;

    for (uint32_t i = 0; i < 5; i++)
        v[i] = image_u32(in);
    (void)image_check(in, v[2] <= 1u && v[3] <= 1u, "a flag is neither 0 "
        "nor 1");
    (void)image_check(in, !memcmp(in->at + 16, &v[1], 4), "its header "
        "holds other ticks than its world");
    (void)image_check(in, image_u32(in) == w->range_count, "it holds "
        "another count of id ranges");
    for (uint32_t i = 0; i < w->range_count && !in->why; i++) {
        low = image_u32(in);
        if (image_check(in, low <= r->bit_words, "an id range starts past "
            "the entities") && in->write)
            w->ranges[i].low = low;
    }
    if (in->write)
        set_world(w, v);
}

static void clear_past(storage_t *r, uint32_t high)
{
    uint32_t words = (high + 63u) / 64u;
    size_t rest = 8u * (size_t)(r->bit_words - words);

    memset(r->index + high, 0, sizeof(*r->index) * (r->w->entities - high));
    if (r->spare)
        memset(r->spare + words, 0, rest);
    memset(r->husks + words, 0, rest);
}

void storage_restore_index(storage_t *r, image_in_t *in)
{
    uint32_t high = image_u32(in);
    uint32_t head = image_u32(in);

    if (!image_check(in, high <= r->w->entities && head < high + !high,
        "its entity index is longer than [budget] entities"))
        return;
    in->high = high;
    image_get(in, r->index, 12ull * high);
    image_pad(in, (8u - 12ull * high % 8u) % 8u);
    image_bits(in, r->spare, high);
    image_bits(in, r->husks, high);
    if (!in->write)
        return;
    r->high = high;
    r->free_head = head;
    clear_past(r, high);
}
