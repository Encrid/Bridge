/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_claim.h"
#include "bridge_cut.h"
#include "storage_ref_close.h"

void storage_settle_target(storage_t *r, uint32_t index)
{
    uint32_t e = r->by_target[index];
    storage_ref_t ref;
    bool cut = BRIDGE_CUT(clear_early);
    bool late;

    while (e) {
        ref = r->refs[e];
        BRIDGE_CLAIM(is_living(r, ref.holder));
        storage_forget_ref(r, e);
        late = bits_has(r->doom_bits, ref.holder);
        if (!(late & !cut))
            clear_named(r, ref.holder, r->types[ref.type], ref.target);
        e = ref.t_next;
    }
}

static void add_type(storage_t *r, uint32_t holder,
    const storage_type_t *type)
{
    uint32_t to = get_value(r, holder, type);
    uint64_t *field;
    bool cleared = false;

    for (uint32_t k = 0; k < type->ref_count; k++) {
        field = ref_field(r, to, type->ref_at[k]);
        if (!*field)
            continue;
        if (is_alive(r, *field))
            storage_add_ref(r, holder, type->id, *field);
        else if (type->ref_at[k] & REF_CASCADE)
            doom_holder(r, holder);
        else
            *field = 0;
        cleared |= !*field;
    }
    if (cleared & !BRIDGE_CUT(clear_unmarked))
        stamp_type(r, r->index[holder].table, type, r->w->ticks);
}

static void settle_holder(storage_t *r, uint32_t holder)
{
    uint64_t *carried = r->scratch;
    uint64_t bits;

    get_carried(r, holder, carried);
    for (uint32_t w = 0; w < r->words; w++) {
        bits = carried[w] & r->ref_types[w];
        while (bits) {
            add_type(r, holder, r->types[w * 64
                + (uint32_t)__builtin_ctzll(bits)]);
            bits &= bits - 1;
        }
    }
}

static void count_used(storage_t *r)
{
    r->ref_used = r->w->references - r->ref_free_after;
    if (r->ref_used > r->ref_peak)
        r->ref_peak = r->ref_used;
}

void storage_settle_refs(storage_t *r)
{
    uint32_t index;

    if (!r->refs)
        return;
    count_used(r);
    storage_forget_held(r);
    for (uint32_t i = 0; i < r->changed_count; i++) {
        index = r->changed[i];
        if (!(r->folded[index] & DROPPED) && !r->by_holder[index]
            && (!index || r->index[index].table != DEAD))
            settle_holder(r, index);
    }
    storage_close_doom(r);
    for (uint32_t i = 0; i < r->changed_count; i++)
        if (is_gone(r, r->changed[i]))
            storage_settle_target(r, r->changed[i]);
}
