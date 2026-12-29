/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage_ref_close.h"

static bool has_dead(const storage_t *r, uint32_t holder,
    const storage_type_t *type)
{
    uint32_t to = get_value(r, holder, type);
    uint64_t named;
    bool dead = false;

    for (uint32_t k = 0; k < type->ref_count; k++) {
        named = *ref_field(r, to, type->ref_at[k]);
        dead |= (type->ref_at[k] & REF_CASCADE) && named
            && !is_alive(r, named);
    }
    return (dead);
}

static bool names_dead(storage_t *r, uint32_t holder)
{
    walk_t walk;
    uint32_t id;
    bool dead = false;

    if (!holder || holder >= r->high || r->index[holder].table == DEAD)
        return (false);
    get_carried(r, holder, r->scratch);
    set_mask(r, r->scratch, r->scratch, r->ref_types);
    walk = walk_set(r->scratch);
    id = walk_next(r, &walk);
    while (id < r->type_room) {
        dead |= has_dead(r, holder, r->types[id]);
        id = walk_next(r, &walk);
    }
    return (dead);
}

static void doom_word(storage_t *r, uint32_t w)
{
    uint64_t bits = r->left_bits[w];
    uint32_t index;

    r->left_bits[w] = 0;
    while (bits) {
        index = w * 64 + (uint32_t)__builtin_ctzll(bits);
        if (names_dead(r, index))
            doom_holder(r, index);
        bits &= bits - 1;
    }
}

void storage_doom_left(storage_t *r)
{
    if (!r->left)
        return;
    r->left = false;
    for (uint32_t w = 0; w * 64 < r->high; w++)
        doom_word(r, w);
}

void storage_seek_left(storage_t *r)
{
    r->left = r->refs != nullptr;
    if (r->left)
        memset(r->left_bits, 0xff, 8u * (size_t)r->bit_words);
}
