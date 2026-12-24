/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_read.h"

static void read_gaps(image_in_t *in, region_t *space, uint32_t count,
    uint32_t used)
{
    uint64_t end = 0;
    range_t gap;

    for (uint32_t i = 0; i < count; i++) {
        gap.at = image_u32(in);
        gap.len = image_u32(in);
        if (!image_check(in, gap.len && (!i || gap.at > end)
            && (uint64_t)gap.at + gap.len < used, "a gap of free space "
            "breaks the order of the gaps"))
            return;
        end = (uint64_t)gap.at + gap.len;
        if (in->write)
            space->gaps[i] = gap;
    }
}

static uint32_t read_region(image_in_t *in, region_t *space)
{
    uint32_t count = image_u32(in);
    uint32_t used = image_u32(in);

    if (!image_check(in, used <= space->len && 8ull * count <= in->end
        - in->pos, "its free space has more gaps than the region holds")
        || !image_check_room(in, region_make_room(space, count), "there is "
            "no memory for the gaps of its free space"))
        return (0);
    read_gaps(in, space, count, used);
    if (in->write) {
        space->count = count;
        space->used = used;
        space->peak = used > space->peak ? used : space->peak;
    }
    return (used);
}

static uint32_t read_block(bridge_world_t *w, image_in_t *in, uint32_t i,
    uint32_t used)
{
    const heap_t *h = &w->heap;
    heap_block_t b = { .at = image_u32(in), .len = 0 };

    b.len = image_u32(in);
    b.owner = image_u64(in);
    b.type = image_u32(in);
    image_pad(in, 4);
    if (!image_check(in, b.at >= h->base + in->last && b.len
        && b.len % HEAP_STEP == 0 && (uint64_t)b.at + b.len <= (uint64_t)
        h->base + used && (b.type & ~HEAP_DYING) < w->max_types, "a "
        "block of the heap is outside the heap or out of order"))
        return (0);
    in->last = b.at + b.len - h->base;
    image_get(in, w->shared + b.at, b.len);
    if (in->write)
        w->heap.blocks[i] = b;
    return (b.type >> 31);
}

static void read_heap(bridge_world_t *w, image_in_t *in)
{
    uint32_t used = read_region(in, &w->heap.space);
    uint32_t count = image_u32(in);
    uint32_t dying = image_u32(in);
    uint32_t doomed = 0;

    if (!image_check(in, count <= w->heap.room, "its heap has more blocks "
        "than the heap holds"))
        return;
    in->last = 0;
    for (uint32_t i = 0; i < count && !in->why; i++)
        doomed += read_block(w, in, i, used);
    if (!image_check(in, doomed == dying, "its count of doomed blocks "
        "differs from its blocks") || !in->write)
        return;
    w->heap.count = count;
    w->heap.dying = dying;
}

void storage_restore_space(storage_t *r, image_in_t *in)
{
    bridge_world_t *w = r->w;
    uint32_t ranges;

    (void)read_region(in, &w->column_space);
    (void)read_region(in, &w->arena_space);
    ranges = image_u32(in);
    image_pad(in, 4);
    read_heap(w, in);
    in->last = 0;
    for (module_t *m = w->modules; m && !in->why; m = m->next)
        storage_restore_share(w, in, m);
    (void)image_check(in, in->last == ranges, "its shares of the arena "
        "count other ranges");
    if (in->write)
        w->arena_ranges = ranges;
}
