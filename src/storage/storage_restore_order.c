/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_read.h"

static uint32_t find_system(const bridge_world_t *w, const uint8_t *name,
    uint32_t len, uint32_t from)
{
    uint32_t j = from;

    while (j < w->system_count && (w->systems[j]->full_len != len
        || memcmp(w->systems[j]->full, name, len)))
        j++;
    return (j);
}

static bool is_named(image_in_t walk, uint32_t count, const char *full)
{
    bool found = false;

    walk.write = false;
    for (uint32_t i = 0; i < count && !found; i++)
        found = image_text(&walk, full);
    return (found);
}

static const module_t *put_system(bridge_world_t *w, image_in_t *in,
    uint32_t i)
{
    uint32_t len = image_u32(in);
    const uint8_t *name = image_take(in, len);
    uint32_t j = name ? find_system(w, name, len, in->write ? i : 0) : 0;
    bridge_system_t *s;

    image_pad(in, (4u - len % 4u) % 4u);
    if (!image_check(in, j < w->system_count, "it names a system that "
        "this world does not have"))
        return (nullptr);
    s = w->systems[j];
    if (in->write) {
        w->systems[j] = w->systems[i];
        w->systems[i] = s;
    }
    return (s->m);
}

void storage_restore_order(storage_t *r, image_in_t *in)
{
    bridge_world_t *w = r->w;
    uint32_t count = image_u32(in);
    image_in_t walk = *in;
    const module_t *m[2] = {};
    uint32_t apart = 0;

    if (!image_check(in, count == w->system_count, "it holds another count "
        "of systems"))
        return;
    for (uint32_t i = 0; i < count && !in->why; i++) {
        m[i % 2] = put_system(w, in, i);
        apart += m[0] != m[1];
        apart -= !i || w->systems[i]->m != w->systems[i - 1]->m;
    }
    for (uint32_t i = 0; i < count && !in->why && !in->write; i++)
        (void)image_check(in, is_named(walk, count, w->systems[i]->full),
            "it leaves out a system of this world");
    (void)image_check(in, !apart, "the systems of a module do not follow "
        "each other");
}
