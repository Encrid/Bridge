/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_claim.h"
#include "bridge_cut.h"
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

static void read_ranges(bridge_world_t *w, image_in_t *in)
{
    id_range_t *g;
    uint32_t low;

    (void)image_check(in, image_u32(in) == w->range_count, "it holds "
        "another count of id ranges");
    for (uint32_t i = 0; i < w->range_count && !in->why; i++) {
        g = &w->ranges[i];
        low = image_u32(in);
        if (image_check(in, low >= g->first / 64u && low <= (uint64_t)g->end
            / 64u + (g->end % 64u != 0), "an id range takes from outside "
            "its range") && in->write)
            g->low = low;
    }
}

void storage_restore_world(storage_t *r, image_in_t *in)
{
    uint32_t v[5];

    for (uint32_t i = 0; i < 5; i++)
        v[i] = image_u32(in);
    (void)image_check(in, v[2] <= 1u && v[3] <= 1u, "a flag is neither 0 "
        "nor 1");
    (void)image_check(in, !memcmp(in->at + 16, &v[1], 4), "its header "
        "holds other ticks than its world");
    read_ranges(r->w, in);
    if (in->write)
        set_world(r->w, v);
}

static void clear_past(storage_t *r, uint32_t high)
{
    uint32_t words = (high + 63u) / 64u;
    size_t rest = 8u * (size_t)(r->bit_words - words);

    if (!BRIDGE_CUT(index_past))
        memset(r->index + high, 0, sizeof(*r->index)
            * (r->w->entities - high));
    if (r->spare && words < r->bit_words)
        BRIDGE_CLAIM(!r->spare[words]);
    memset(r->husks + words, 0, rest);
}

void storage_restore_index(storage_t *r, image_in_t *in)
{
    uint32_t high = image_u32(in);
    uint32_t head = image_u32(in);
    uint32_t n = r->w->range_count * !BRIDGE_CUT(restore_range_end);

    if (!image_check(in, high && high <= r->w->entities && head < high,
        "its entity index is empty or longer than [budget] entities")
        || !image_check(in, !n || high >= r->w->ranges[n - 1].end,
        "its entity index ends before the last id range"))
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
