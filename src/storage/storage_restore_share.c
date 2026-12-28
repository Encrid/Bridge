/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bridge_cut.h"
#include "storage.h"
#include "storage_read.h"

static bool take_room(module_t *m, uint32_t count)
{
    range_t *owned;

    if (count <= m->own_room)
        return (true);
    owned = realloc(m->owned, (size_t)count * sizeof(*owned));
    if (!owned)
        return (false);
    memset(owned + m->own_room, 0, (count - m->own_room) * sizeof(*owned));
    m->owned = owned;
    m->own_room = count;
    return (true);
}

static void read_range(bridge_world_t *w, image_in_t *in, module_t *m,
    const uint32_t *v)
{
    range_t range = { image_u32(in), 0 };
    uint32_t i = v[4];
    uint32_t used;

    range.len = image_u32(in);
    if (!image_check(in, (range.len || BRIDGE_CUT(share_empty))
        && range.at >= w->arena && (uint64_t)range.at + range.len
        <= (uint64_t)w->arena + w->arena_len
        && ((range.at - w->arena) | range.len) % 8 == 0, "a share is outside "
        "the persistent arena"))
        return;
    used = i + 1u < v[1] ? range.len : 0;
    if (i + 1u == v[1] && image_check(in, v[2] >= range.at && (uint64_t)v[2]
        + v[3] == (uint64_t)range.at + range.len && v[3] % 8 == 0, "the use "
        "of a share is outside the share"))
        used = v[2] - range.at;
    image_get(in, w->shared + range.at, used);
    if (in->write)
        m->owned[i] = range;
}

static void put_cursors(module_t *m, const uint32_t *v)
{
    m->own_count = v[0];
    m->own_next = v[1];
    m->arena_at = v[2];
    m->arena_left = v[3];
    m->arena_share = 0;
    for (uint32_t i = 0; i < v[0]; i++)
        m->arena_share += m->owned[i].len;
}

void storage_restore_share(bridge_world_t *w, image_in_t *in, module_t *m)
{
    uint32_t v[5] = {};

    for (uint32_t i = 0; i < 4; i++)
        v[i] = image_u32(in);
    if (!image_check(in, v[1] <= v[0] && 8ull * v[0] <= in->end - in->pos
        && (!v[0] || v[1]), "a share has more ranges than the image holds")
        || !image_check(in, v[0] || !(v[2] | v[3]), "the use of a share is "
            "outside the share")
        || !image_check_room(in, take_room(m, v[0]), "there is no memory "
            "for the ranges of a share"))
        return;
    for (v[4] = 0; v[4] < v[0] && !in->why; v[4]++)
        read_range(w, in, m, v);
    in->last += v[0];
    if (in->write)
        put_cursors(m, v);
}
