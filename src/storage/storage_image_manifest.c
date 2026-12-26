/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"

static void put_modules(const bridge_world_t *w, image_out_t *o)
{
    image_put_u32(o, w->module_count);
    for (const module_t *m = w->modules; m; m = m->next) {
        image_put_text(o, m->identity);
        image_put_u32(o, m->split);
    }
}

static void put_id(const bridge_world_t *w, uint32_t id, image_out_t *o)
{
    const declared_type_t *c;

    for (uint32_t i = 0; i < w->listed_count; i++) {
        c = w->listed[i];
        if (c->type->id != id)
            continue;
        image_put_u32(o, id);
        image_put_u32(o, c->type->slot);
        image_put_u32(o, (uint32_t)c->storage);
        image_put_u32(o, c->size);
        image_put_u64(o, c->fingerprint);
        image_put_text(o, c->name);
    }
}

static void put_systems(const bridge_world_t *w, image_out_t *o)
{
    const bridge_system_t *s;

    image_put_u32(o, w->system_count);
    for (uint32_t i = 0; i < w->system_count; i++) {
        s = w->systems[i];
        image_put_u32(o, s->full_len);
        image_put(o, s->full, s->full_len);
        image_put_zero(o, (4u - s->full_len % 4u) % 4u);
    }
}

void storage_image_kinds(const storage_t *r, image_out_t *o)
{
    put_modules(r->w, o);
    image_put_u32(o, r->w->listed_count);
    for (uint32_t id = 0; id < r->type_room; id++)
        put_id(r->w, id, o);
}

void storage_image_manifest(const storage_t *r, image_out_t *o)
{
    storage_image_kinds(r, o);
    put_systems(r->w, o);
    storage_image_found(r->w, o);
}
