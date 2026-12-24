/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"
#include "reload.h"

static module_t *alloc_record(reloading_t *r)
{
    const module_t *old = r->old;
    module_t *n = module_record(r->w, r->a, r->on);
    uint64_t *ids = nullptr;

    if (!n)
        return (nullptr);
    n->owned = calloc(old->own_count + 1, sizeof(*n->owned));
    if (n->id_room < old->id_count)
        ids = realloc(n->ids, old->id_count * sizeof(*ids));
    if (ids) {
        n->ids = ids;
        n->id_room = old->id_count;
    }
    if (n->owned && n->id_room >= old->id_count)
        return (n);
    (void)bridge_lacks(r->w, nullptr, "a reloaded module's record");
    module_discard(r->w, n);
    return (nullptr);
}

static void take_ids(module_t *n, const module_t *old)
{
    bool stopped = BRIDGE_CUT(revive);

    n->stopped = old->stopped & stopped;
    if (old->id_count)
        memcpy(n->ids, old->ids, old->id_count * sizeof(*n->ids));
    n->id_count = old->id_count;
    n->id_next = old->id_next;
    n->ids_log = old->ids_log;
    n->config = old->config;
}

static void take_share(const reloading_t *r, module_t *n, const module_t *old)
{
    uint32_t at = r->w->arena + r->extra_at;

    n->arena_share = old->arena_share + r->extra;
    n->arena_at = old->arena_at;
    n->arena_left = old->arena_left + (r->in_place ? r->extra : 0);
    if (old->own_count)
        memcpy(n->owned, old->owned, old->own_count * sizeof(*n->owned));
    n->own_count = old->own_count;
    n->own_next = old->own_next;
    n->own_room = old->own_count + 1;
    if (r->in_place)
        n->owned[n->own_count - 1].len += r->extra;
    if (r->in_place || !r->extra)
        return;
    n->owned[n->own_count++] = (range_t){ at, r->extra };
    if (old->own_count)
        return;
    n->arena_at = at;
    n->arena_left = r->extra;
    n->own_next = 1;
}

int reload_make_record(reloading_t *r)
{
    r->n = alloc_record(r);
    if (r->n)
        return (0);
    reload_give_back(r);
    return (1);
}

void reload_take_cursors(reloading_t *r)
{
    take_ids(r->n, r->old);
    take_share(r, r->n, r->old);
}
