/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_ref.h"

static uint32_t count_fields(const storage_t *r, uint32_t holder,
    const storage_type_t *type, uint64_t target)
{
    uint32_t to = get_value(r, holder, type);
    uint32_t count = 0;

    for (uint32_t k = 0; to && k < type->ref_count; k++)
        count += *ref_field(r, to, type->ref_at[k]) == target;
    return (count);
}

static uint32_t count_entries(const storage_t *r, uint32_t holder,
    uint32_t type, uint64_t target)
{
    uint32_t e = r->by_holder[holder];
    uint32_t count = 0;

    while (e) {
        count += r->refs[e].type == type && r->refs[e].target == target;
        e = r->refs[e].h_next;
    }
    return (count);
}

static uint32_t count_type(const storage_t *r, uint32_t holder,
    const storage_type_t *type)
{
    uint32_t to = get_value(r, holder, type);
    uint32_t count = 0;
    uint32_t first;
    uint64_t v;

    for (uint32_t k = 0; to && k < type->ref_count; k++) {
        v = *ref_field(r, to, type->ref_at[k]);
        first = 0;
        while (first < k && *ref_field(r, to, type->ref_at[first]) != v)
            first++;
        count += v && first == k;
    }
    return (count);
}

static uint32_t count_wanted(storage_t *r, uint32_t holder)
{
    uint64_t *carried = r->scratch;
    uint64_t bits = 0;
    uint32_t w = 0;
    uint32_t n = 0;

    get_carried(r, holder, carried);
    while (bits || w < r->words) {
        if (!bits) {
            bits = carried[w] & r->ref_types[w];
            w++;
            continue;
        }
        n += count_type(r, holder, r->types[(w - 1u) * 64
            + (uint32_t)__builtin_ctzll(bits)]);
        bits &= bits - 1;
    }
    return (n);
}

bool storage_refs_same(storage_t *r, uint32_t holder)
{
    const storage_ref_t *ref;
    uint32_t e = r->by_holder[holder];
    uint32_t n;

    if (!e || (holder && r->index[holder].table == DEAD))
        return (false);
    n = count_wanted(r, holder);
    while (e) {
        ref = &r->refs[e];
        if (!n || !count_fields(r, holder, r->types[ref->type], ref->target)
            || count_entries(r, holder, ref->type, ref->target) != 1)
            return (false);
        n--;
        e = ref->h_next;
    }
    return (!n);
}
