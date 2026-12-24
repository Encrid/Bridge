/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"
#include "storage_space_marks.h"

static void put_region(const region_t *space, image_out_t *o)
{
    image_put_u32(o, space->count);
    image_put_u32(o, space->used);
    image_put(o, space->gaps, 8ull * space->count);
}

static void put_heap(const storage_t *r, image_out_t *o)
{
    const heap_t *h = &r->w->heap;
    const heap_block_t *b;

    put_region(&h->space, o);
    image_put_u32(o, h->count);
    image_put_u32(o, h->dying);
    if (storage_image_heap_part(r, o))
        return;
    for (uint32_t i = 0; i < h->count; i++) {
        b = &h->blocks[i];
        image_put_u32(o, b->at);
        image_put_u32(o, b->len);
        image_put_u64(o, b->owner);
        image_put_u32(o, b->type);
        image_put_u32(o, 0);
        image_put(o, r->w->shared + b->at, b->len);
    }
}

static void put_share(const storage_t *r, const module_t *m,
    image_out_t *o)
{
    const range_t *range;
    uint32_t len;

    image_put_u32(o, m->own_count);
    image_put_u32(o, m->own_next);
    image_put_u32(o, m->arena_at);
    image_put_u32(o, m->arena_left);
    for (uint32_t i = 0; i < m->own_count; i++) {
        range = &m->owned[i];
        len = module_use(m, i);
        image_put_u32(o, range->at);
        image_put_u32(o, range->len);
        if (storage_image_share_part(r, range, len, o))
            continue;
        image_put(o, r->w->shared + range->at, len);
        image_put_zero(o, (8u - len % 8u) % 8u);
    }
}

void storage_image_space(const storage_t *r, image_out_t *o)
{
    const bridge_world_t *w = r->w;

    put_region(&w->column_space, o);
    put_region(&w->arena_space, o);
    image_put_u32(o, w->arena_ranges);
    image_put_u32(o, 0);
    put_heap(r, o);
    if (o->delta) {
        image_put_u32(o, storage_image_shares_parted(r, o));
        image_put_u32(o, 0);
    }
    for (const module_t *m = w->modules; m; m = m->next)
        put_share(r, m, o);
}
