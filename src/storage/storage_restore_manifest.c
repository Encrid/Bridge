/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_image.h"
#include "storage_read.h"

void storage_read_modules(const bridge_world_t *w, image_in_t *in)
{
    bool same = image_u32(in) == w->module_count;

    for (const module_t *m = w->modules; same && m; m = m->next)
        same = image_text(in, m->identity) && image_u32(in) == m->split;
    (void)image_check(in, same, "its modules differ from the modules of "
        "this world");
}

static void read_type(const bridge_world_t *w, image_in_t *in,
    const declared_type_t *c)
{
    uint64_t at = in->pos;
    uint32_t id = image_u32(in);
    uint32_t slot = image_u32(in);
    uint32_t kept = image_u32(in);
    uint32_t size = image_u32(in);
    uint64_t print = image_u64(in);
    bool same = id == c->type->id && slot == c->type->slot
        && kept == (uint32_t)c->storage && size == c->size
        && print == c->fingerprint;

    if (image_text(in, c->name) && same)
        return;
    if (!in->why)
        storage_say_moved(w, in, in->at + at);
    (void)image_refuse(in, "its types differ from the types of this world");
}

declared_type_t *storage_find_declared(const bridge_world_t *w, uint32_t id)
{
    uint32_t i = 0;

    while (i < w->listed_count && w->listed[i]->type->id != id)
        i++;
    return (i < w->listed_count ? w->listed[i] : nullptr);
}

static void read_id(const bridge_world_t *w, image_in_t *in, uint32_t id)
{
    for (uint32_t i = 0; i < w->listed_count && !in->why; i++)
        if (w->listed[i]->type->id == id)
            read_type(w, in, w->listed[i]);
}

void storage_restore_manifest(storage_t *r, image_in_t *in)
{
    storage_read_modules(r->w, in);
    (void)image_check(in, image_u32(in) == r->w->listed_count, "it holds "
        "another count of types");
    for (uint32_t id = 0; id < r->type_room && !in->why; id++)
        read_id(r->w, in, id);
    storage_restore_order(r, in);
    if (!in->why)
        storage_restore_found(r, in);
}
