/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_claim.h"
#include "bridge_cut.h"
#include "storage_change.h"
#include "storage_forget.h"
#include "storage_ref_close.h"

static bool is_carried(const storage_t *r, const storage_ref_t *ref)
{
    if (ref->holder && r->index[ref->holder].table == DEAD)
        return (false);
    return (get_value(r, ref->holder, r->types[ref->type]) != 0);
}

static void count_all(storage_t *r)
{
    uint32_t used = 0;

    for (uint32_t index = 0; index < r->high; index++) {
        if (index && r->index[index].table == DEAD)
            continue;
        get_carried(r, index, r->scratch);
        used += count_refs(r, r->scratch);
    }
    r->ref_used = used;
}

void storage_mend_refs(storage_t *r)
{
    const uint32_t end = r->high * !BRIDGE_CUT(mend_early);

    if (!r->refs)
        return;
    for (uint32_t e = 1; e < r->ref_high; e++)
        if (r->refs[e].type != REF_FREE && !is_carried(r, &r->refs[e]))
            storage_forget_ref(r, e);
    for (uint32_t index = 1; index < end; index++)
        if (r->index[index].table == DEAD)
            storage_doom_holders(r, index);
    storage_close_doom(r);
    for (uint32_t index = 1; index < r->high; index++)
        if (r->index[index].table == DEAD)
            storage_settle_target(r, index);
    storage_doom(r);
    for (uint32_t e = 1; e < r->ref_high; e++)
        BRIDGE_CLAIM(r->refs[e].type == REF_FREE
            || is_alive(r, r->refs[e].target));
    count_all(r);
}

void storage_settle_single(storage_t *r, uint32_t added)
{
    if (!r->refs | BRIDGE_CUT(storage_seed_refs))
        return;
    r->ref_free_after = r->w->references - r->ref_used - added;
    begin_entity(r, 0);
    storage_settle_refs(r);
    forget_changed(r);
}
