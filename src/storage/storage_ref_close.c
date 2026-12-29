/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_claim.h"
#include "bridge_cut.h"
#include "storage_ref_close.h"

void storage_forget_held(storage_t *r)
{
    const uint32_t count = r->changed_count * !BRIDGE_CUT(forget_held);
    uint32_t index;

    for (uint32_t i = 0; i < count; i++) {
        index = r->changed[i];
        if (r->folded[index] & DROPPED)
            continue;
        while (r->by_holder[index] && !storage_refs_same(r, index))
            storage_forget_ref(r, r->by_holder[index]);
    }
}

static bool is_cascade(const storage_t *r, const storage_ref_t *ref)
{
    const storage_type_t *type = r->types[ref->type];
    uint32_t to = get_value(r, ref->holder, type);
    bool found = false;

    for (uint32_t k = 0; to && k < type->ref_count; k++)
        found |= (*ref_field(r, to, type->ref_at[k]) == ref->target)
            & ((type->ref_at[k] & REF_CASCADE) != 0);
    return (found);
}

void storage_doom_holders(storage_t *r, uint32_t target)
{
    const storage_ref_t *ref;

    for (uint32_t e = r->by_target[target]; e; e = ref->t_next) {
        ref = &r->refs[e];
        BRIDGE_CLAIM(is_living(r, ref->holder));
        if (ref->holder && is_cascade(r, ref))
            doom_holder(r, ref->holder);
    }
}

static bool leaves_husk(storage_t *r, uint32_t index)
{
    uint64_t kept = 0;

    get_carried(r, index, r->scratch);
    for (uint32_t w = 0; w < r->words; w++)
        kept |= r->scratch[w] & r->husk_types[w];
    return (kept != 0);
}

void storage_close_doom(storage_t *r, bool left)
{
    for (uint32_t i = 0; i < r->changed_count; i++)
        if (is_gone(r, r->changed[i]))
            storage_doom_holders(r, r->changed[i]);
    if (left)
        storage_doom_left(r);
    for (uint32_t i = 0; i < r->doomed_count; i++)
        if (!leaves_husk(r, r->doomed[i]))
            storage_doom_holders(r, r->doomed[i]);
}
