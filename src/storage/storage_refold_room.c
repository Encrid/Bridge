/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_claim.h"
#include "bridge_cut.h"
#include "storage_apply.h"
#include "storage_forget.h"
#include "storage_moving.h"

static bool find_room(storage_t *r)
{
    uint32_t i = 0;

    for (uint32_t k = 0; k < r->changed_count; k++)
        reserve_one(r, r->changed[k]);
    for (uint32_t k = 0; k < r->changed_count; k++)
        room_one(r, r->changed[k]);
    storage_room_refs(r, !BRIDGE_CUT(move_refs_first));
    while (i < r->changed_count && !(r->folded[r->changed[i]] & DROPPED))
        i++;
    return (i == r->changed_count);
}

static bool plan_moves(storage_moving_t *v)
{
    storage_t *r = v->c.r;
    uint32_t count = r->changed_count;
    bool fits;

    storage_open_plan(r, &v->plan);
    fits = find_room(r);
    storage_close_plan(r, &v->plan);
    for (uint32_t i = 0; i < count; i++)
        r->folded[r->changed[i]] = TOUCHED;
    r->changed_count = count;
    return (fits);
}

bool storage_fold_moves(storage_moving_t *v, bool tries)
{
    storage_t *r = v->c.r;
    bool fits;
    bool made;

    storage_fold_carriers(&v->c);
    fits = plan_moves(v);
    made = fits;
    if (fits && !tries)
        made = find_room(r);
    BRIDGE_CLAIM(made == fits);
    if (made && !tries)
        return (true);
    for (uint32_t i = 0; i < r->changed_count; i++)
        r->folded[r->changed[i]] = 0;
    r->changed_count = 0;
    return (made);
}
