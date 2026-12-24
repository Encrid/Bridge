/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "module.h"

uint64_t module_round_share(int64_t persistent)
{
    if (persistent <= 0)
        return (0);
    return (((uint64_t)persistent + 7u) & ~7ull);
}

void module_give_share(bridge_world_t *w, const range_t *owned,
    uint32_t own_count)
{
    bool kept = BRIDGE_CUT(give_share);

    own_count *= (uint32_t)!kept;
    for (uint32_t i = 0; i < own_count; i++)
        region_give(&w->arena_space, owned[i].at - w->arena, owned[i].len);
    w->arena_ranges -= own_count;
}

void module_settle_share(bridge_world_t *w, module_t *m)
{
    bool kept = BRIDGE_CUT(settle_share);

    module_give_share(w, m->owned, m->own_count * (uint32_t)!kept);
}
