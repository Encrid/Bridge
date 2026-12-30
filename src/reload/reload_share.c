/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "reload.h"

static void grow_in_place(reloading_t *r)
{
    const module_t *old = r->old;
    region_t *space = &r->w->arena_space;
    uint32_t at;

    if (!old->own_count || old->own_next != old->own_count)
        return;
    r->last = old->owned[old->own_count - 1];
    at = r->last.at - r->w->arena;
    r->in_place = region_grow(space, at, r->last.len, r->last.len + r->extra);
}

static int take_range(reloading_t *r, int64_t wants, uint64_t extra)
{
    bridge_world_t *w = r->w;
    uint32_t left = region_get_most(&w->arena_space) + r->old->arena_share;
    bool refuse = BRIDGE_CUT(take_range);

    if (!region_make_room(&w->arena_space, w->arena_ranges + 1))
        return (bridge_lacks(w, nullptr, "one more range of the persistent "
            "arena"));
    if (((extra > UINT32_MAX) | refuse)
        || !region_take(&w->arena_space, (uint32_t)extra, &r->extra_at))
        return (reload_refuse(r, "its persistent of %lld bytes does not fit "
            "in the %u left of [budget] persistent", (long long)wants, left));
    w->arena_ranges++;
    return (0);
}

static int grow_share(reloading_t *r)
{
    const module_t *old = r->old;
    int64_t wants = r->a->cfg.persistent > 0 ? r->a->cfg.persistent : 0;
    uint64_t share = module_round_share(wants);
    uint64_t extra = share > old->arena_share || BRIDGE_CUT(share_brought)
        ? share - old->arena_share : 0;
    bool same = BRIDGE_CUT(grow_share);

    if (!extra | same)
        return (0);
    if (extra <= UINT32_MAX) {
        r->extra = (uint32_t)extra;
        grow_in_place(r);
    }
    if (r->in_place || !take_range(r, wants, extra))
        return (0);
    r->extra = 0;
    return (1);
}

int reload_grow_shares(reloading_t *reloads, uint32_t count)
{
    uint32_t i = 0;

    while (i < count && !grow_share(&reloads[i]))
        i++;
    return (i < count);
}

void reload_give_back(reloading_t *r)
{
    bridge_world_t *w = r->w;
    uint32_t end = r->last.at - w->arena + r->last.len;

    if (r->in_place)
        region_give(&w->arena_space, end, r->extra);
    if (r->extra && !r->in_place) {
        region_give(&w->arena_space, r->extra_at, r->extra);
        w->arena_ranges--;
    }
    r->extra = 0;
    r->in_place = false;
}
