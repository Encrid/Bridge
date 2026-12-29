/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_REF_H
    #define BRIDGE_SRC_STORAGE_REF_H

    #include "bridge_cut.h"
    #include "storage_carried.h"
    #include "storage_fold.h"
    #include "storage_husk.h"
    #include "storage_stamp.h"
    #include "storage_tell.h"
    #include "storage_value.h"

constexpr uint32_t REF_CASCADE = 1;
constexpr uint32_t REF_FREE = UINT32_MAX;

void storage_settle_single(storage_t *r, uint32_t added);

bool storage_refs_same(storage_t *r, uint32_t holder);

static inline uint32_t count_refs(const storage_t *r, const uint64_t *set)
{
    uint32_t count = 0;
    uint64_t bits;

    for (uint32_t w = 0; w < r->words; w++) {
        bits = set[w] & r->ref_types[w];
        while (bits) {
            count += r->types[w * 64 + (uint32_t)__builtin_ctzll(bits)]
                ->ref_count;
            bits &= bits - 1;
        }
    }
    return (count);
}

static inline uint64_t *ref_field(const storage_t *r, uint32_t to,
    uint32_t ref)
{
    return ((uint64_t *)(void *)(r->w->shared + to + (ref >> 1)));
}

static inline uint64_t get_holder_id(const storage_t *r, uint32_t holder)
{
    if (!holder)
        return (BRIDGE_CUT(holder_single));
    return ((uint64_t)r->index[holder].generation << 32 | holder);
}

static inline void doom_holder(storage_t *r, uint32_t holder)
{
    bool cut = BRIDGE_CUT(doom_husk);
    bool husk = is_husk(r, holder);

    if ((husk & !cut) || bits_has(r->doom_bits, holder))
        return;
    bits_set(r->doom_bits, holder);
    r->doomed[r->doomed_count] = holder;
    r->doomed_count++;
}

static inline void clear_named(storage_t *r, uint32_t holder,
    const storage_type_t *type, uint64_t target)
{
    uint32_t to = get_value(r, holder, type);
    uint64_t *field;
    bool cleared = false;

    for (uint32_t k = 0; to && k < type->ref_count; k++) {
        field = ref_field(r, to, type->ref_at[k]);
        if (*field != target)
            continue;
        if (type->ref_at[k] & REF_CASCADE)
            doom_holder(r, holder);
        else
            *field = 0;
        cleared |= !(type->ref_at[k] & REF_CASCADE);
    }
    if (cleared)
        stamp_type(r, r->index[holder].table, type, r->w->ticks);
}

#endif
