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

static void put_system(bridge_world_t *w, image_in_t *in, uint32_t i)
{
    uint32_t len = image_u32(in);
    const uint8_t *name = image_take(in, len);
    uint32_t j = name ? find_system(w, name, len, in->write ? i : 0) : 0;
    bridge_system_t *s;

    image_pad(in, (4u - len % 4u) % 4u);
    if (!image_check(in, j < w->system_count, "it names a system that "
        "this world does not have") || !in->write)
        return;
    s = w->systems[i];
    w->systems[i] = w->systems[j];
    w->systems[j] = s;
}

void storage_restore_order(storage_t *r, image_in_t *in)
{
    bridge_world_t *w = r->w;
    uint32_t count = image_u32(in);
    image_in_t walk = *in;

    if (!image_check(in, count == w->system_count, "it holds another count "
        "of systems"))
        return;
    for (uint32_t i = 0; i < count && !in->why; i++)
        put_system(w, in, i);
    for (uint32_t i = 0; i < count && !in->why && !in->write; i++)
        (void)image_check(in, is_named(walk, count, w->systems[i]->full),
            "it leaves out a system of this world");
}
