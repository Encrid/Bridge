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

bool storage_is_kind(const declared_type_t *c, image_in_t *in)
{
    uint32_t id = image_u32(in);
    uint32_t slot = image_u32(in);
    uint32_t kept = image_u32(in);
    uint32_t size = image_u32(in);
    uint64_t print = image_u64(in);
    bool same = id == c->type->id && slot == c->type->slot
        && kept == (uint32_t)c->storage && size == c->size
        && print == c->fingerprint;

    return (image_text(in, c->name) && same);
}

declared_type_t *storage_find_declared(const bridge_world_t *w, uint32_t id)
{
    const storage_t *r = w->storage;
    declared_type_t *c = id < r->type_room && r->types[id]
        ? r->types[id]->declared : nullptr;

    return (c && !c->superseded ? c : nullptr);
}

static void read_types(const bridge_world_t *w, image_in_t *in)
{
    const declared_type_t *c;
    uint64_t at = in->pos;
    bool same = true;

    for (uint32_t id = 0; id < w->storage->type_room && same; id++) {
        c = storage_find_declared(w, id);
        same = !c || storage_is_kind(c, in);
    }
    if (same || in->why)
        return;
    in->pos = at;
    storage_say_moved(w, in);
}

void storage_restore_manifest(storage_t *r, image_in_t *in)
{
    storage_read_modules(r->w, in);
    if (image_check(in, image_u32(in) == r->w->listed_count, "it holds "
        "another count of types"))
        read_types(r->w, in);
    storage_restore_order(r, in);
    if (!in->why)
        storage_restore_found(r, in);
}
