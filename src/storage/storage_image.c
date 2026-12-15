/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_image.h"

static const image_section_fn_t SECTIONS[IMAGE_SECTIONS] = {
    storage_image_manifest, storage_image_world, storage_image_index,
    storage_image_tables, storage_image_rows, storage_image_cells,
    storage_image_refs, storage_image_space, storage_image_modules,
    storage_image_systems, storage_image_messages
};

static void put_section(const storage_t *r, image_out_t *o, uint32_t id)
{
    image_out_t count = { .since = o->since, .delta = o->delta };

    SECTIONS[id](r, &count);
    image_put_u32(o, id + 1u);
    image_put_u32(o, 0);
    image_put_u64(o, count.len);
    SECTIONS[id](r, o);
    image_put_zero(o, (8u - count.len % 8u) % 8u);
}

void storage_image_sections(const storage_t *r, image_out_t *o)
{
    for (uint32_t id = 0; id < IMAGE_SECTIONS; id++)
        put_section(r, o, id);
}

static void put_head(const storage_t *r, image_out_t *o, uint32_t kind,
    uint64_t len)
{
    image_put_u64(o, IMAGE_MAGIC);
    image_put_u32(o, IMAGE_VERSION);
    image_put_u32(o, kind);
    image_put_u32(o, r->w->ticks);
    image_put_u32(o, IMAGE_SECTIONS);
    image_put_u64(o, len);
    image_put_u64(o, storage_image_shape(r));
}

uint64_t storage_take_image(const storage_t *r, uint8_t *at, uint64_t room)
{
    image_out_t count = { .len = IMAGE_HEAD };
    image_out_t o = { .at = at };

    storage_image_sections(r, &count);
    if (!at || count.len > room)
        return (count.len);
    put_head(r, &o, IMAGE_FULL, count.len);
    storage_image_sections(r, &o);
    return (count.len);
}

uint64_t storage_take_delta(const storage_t *r, uint32_t since, uint8_t *at,
    uint64_t room)
{
    image_out_t count = { .len = IMAGE_DELTA_HEAD, .since = since,
        .delta = true };
    image_out_t o = { .at = at, .since = since, .delta = true };

    storage_image_sections(r, &count);
    if (!at || count.len > room)
        return (count.len);
    put_head(r, &o, IMAGE_DELTA, count.len);
    image_put_u32(&o, since);
    image_put_u32(&o, 0);
    image_put_u64(&o, storage_sum_image(r));
    storage_image_sections(r, &o);
    return (count.len);
}
