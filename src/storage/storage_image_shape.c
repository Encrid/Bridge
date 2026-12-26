/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"

static void put_budget(const bridge_world_t *w, image_out_t *o)
{
    const uint32_t limits[] = {
        w->entities, w->arena_len, w->heap_len, w->messages_len,
        w->columns_len, w->max_modules, w->tables, w->max_types,
        w->max_systems, w->max_terms, w->references, w->sparse_sets,
        w->direct_indexed
    };

    image_put(o, limits, sizeof(limits));
}

static void put_knobs(const bridge_world_t *w, image_out_t *o)
{
    const uint32_t knobs[] = {
        w->observer_passes, w->table_growth, w->table_hash_fill,
        w->table_retry, w->table_keep, w->track_changes, w->range_count,
        w->phase_count, w->order.n, w->order.pair_count
    };

    image_put(o, knobs, sizeof(knobs));
    for (uint32_t i = 0; i < w->range_count; i++) {
        image_put_text(o, w->ranges[i].module ? w->ranges[i].module : "");
        image_put_u32(o, w->ranges[i].first);
        image_put_u32(o, w->ranges[i].end);
    }
}

static void put_order(const bridge_world_t *w, image_out_t *o)
{
    for (uint32_t i = 0; i < w->phase_count; i++)
        image_put_text(o, w->phases[i]);
    for (uint32_t i = 0; i < w->order.n; i++)
        image_put_text(o, w->order.names[i]);
    image_put(o, w->order.pairs, 8ull * w->order.pair_count);
}

static void put_systems(const bridge_world_t *w, image_out_t *o)
{
    uint64_t sum = 0;
    image_out_t one;

    for (uint32_t i = 0; i < w->system_count; i++) {
        one = (image_out_t){ .hash = IMAGE_SHAPE_BASIS, .hashing = true };
        image_put(&one, w->systems[i]->full, w->systems[i]->full_len);
        sum += one.hash;
    }
    image_put_u32(o, w->system_count);
    image_put_u64(o, sum);
}

uint64_t storage_image_shape(const storage_t *r)
{
    image_out_t o = { .hash = IMAGE_SHAPE_BASIS, .hashing = true };

    image_put_u32(&o, IMAGE_VERSION);
    storage_image_kinds(r, &o);
    put_systems(r->w, &o);
    put_budget(r->w, &o);
    put_knobs(r->w, &o);
    put_order(r->w, &o);
    return (o.hash);
}
