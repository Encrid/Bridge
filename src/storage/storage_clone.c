/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_clone.h"
#include "storage_list.h"
#include "storage_place.h"

static void copy_value(storage_t *r, uint32_t from, uint32_t to,
    const storage_type_t *type)
{
    uint32_t at = get_value(r, from, type);
    uint32_t into = get_value(r, to, type);

    memcpy(r->w->shared + into, r->w->shared + at, type->size);
    if (type->kept == BRIDGE_TOGGLE)
        copy_bit(r, from, to, type);
    stamp_type(r, r->index[to].table, type, r->w->ticks);
}

static void remap_value(storage_t *r, uint32_t to, const storage_type_t *type,
    const clone_group_t *g)
{
    uint32_t value = get_value(r, to, type);
    uint64_t *field;

    for (uint32_t k = 0; k < type->ref_count + type->keep_count; k++) {
        field = ref_field(r, value, type->ref_at[k]);
        *field = map_id(g, *field);
    }
}

static void copy_word(storage_t *r, uint64_t from, uint32_t to,
    const clone_group_t *g)
{
    uint32_t w = g->word;
    uint64_t bits = get_work(r, to)[w];
    const storage_type_t *type;

    while (bits) {
        type = r->types[w * 64 + (uint32_t)__builtin_ctzll(bits)];
        bits &= bits - 1;
        if (!storage_has_type(r, from, type))
            continue;
        copy_value(r, (uint32_t)from, to, type);
        remap_value(r, to, type, g);
        if (!type->list_count)
            continue;
        storage_doom_lists(r, id_of(r, to) * !BRIDGE_CUT(clone_over), type);
        g->m->left[3] += storage_copy_lists(r, from, to, type);
    }
}

static void place_pair(storage_t *r, clone_group_t *g, uint32_t i)
{
    uint64_t pair[2];
    uint32_t to;
    uint8_t folded;
    bool cut = BRIDGE_CUT(storage_clone_stray);

    memcpy(pair, g->pairs + 16u * i, 16);
    to = (uint32_t)pair[1];
    folded = r->folded[to];
    if (folded & DROPPED) {
        g->m->left[folded & SHORT ? 1 : 2 * ((folded & SHORT_REFS) != 0)]++;
        return;
    }
    storage_doom_seated(r, to);
    place_one(r, to);
    if (folded & DESTROYED || ((!is_alive(r, pair[0])) & !cut)
        || r->folded[(uint32_t)pair[0]] & CLONED)
        return;
    for (g->word = 0; g->word < r->words; g->word++)
        copy_word(r, pair[0], to, g);
}

void storage_place_group(storage_t *r, clone_group_t *g)
{
    uint64_t made;
    bool cut = BRIDGE_CUT(clone_gone_place);

    for (uint32_t i = 0; i < g->count; i++) {
        memcpy(&made, g->pairs + 16u * i + 8u, sizeof(made));
        if (is_alive(r, made) | cut)
            place_pair(r, g, i);
    }
}
