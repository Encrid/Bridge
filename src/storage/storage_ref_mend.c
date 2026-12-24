/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_change.h"
#include "storage_forget.h"
#include "storage_ref.h"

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
    storage_ref_t ref;

    for (uint32_t e = 1; r->refs && e < r->ref_high; e++) {
        ref = r->refs[e];
        if (ref.type == REF_FREE)
            continue;
        if (!is_carried(r, &ref))
            storage_forget_ref(r, e);
        else if (!is_alive(r, ref.target)) {
            storage_forget_ref(r, e);
            clear_named(r, ref.holder, r->types[ref.type], ref.target);
        }
    }
    if (!r->refs)
        return;
    storage_doom(r);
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
