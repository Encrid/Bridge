/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bridge_cut.h"
#include "storage_apply.h"
#include "storage_change.h"
#include "storage_forget.h"
#include "storage_list.h"
#include "storage_ref_close.h"

bool storage_make_refs(storage_t *r)
{
    size_t entities = r->w->entities;

    if (!r->w->references)
        return (true);
    r->ref_types = calloc(r->words, 8);
    r->refs = calloc((size_t)r->w->references + 1, sizeof(*r->refs));
    r->by_target = calloc(entities, sizeof(*r->by_target));
    r->by_holder = calloc(entities, sizeof(*r->by_holder));
    r->doom_bits = calloc(r->bit_words, 8);
    r->doomed = calloc(entities, sizeof(*r->doomed));
    r->left_bits = calloc(r->bit_words, 8);
    r->ref_high = 1;
    if (!r->ref_types || !r->refs || !r->by_target || !r->by_holder)
        return (false);
    return (r->doom_bits && r->doomed && r->left_bits);
}

void storage_drop_refs(storage_t *r)
{
    for (uint32_t id = 0; r->types && id < r->type_room; id++)
        if (r->types[id]) {
            free(r->types[id]->ref_at);
            free(r->types[id]->lists);
        }
    free(r->ref_types);
    free(r->refs);
    free(r->by_target);
    free(r->by_holder);
    free(r->doom_bits);
    free(r->doomed);
    free(r->left_bits);
}

void storage_room_refs(storage_t *r, bool moves)
{
    uint32_t count = r->refs ? r->changed_count : 0;
    uint32_t index;
    uint32_t before;
    uint32_t after;

    r->ref_free_after = r->w->references - r->ref_used;
    for (uint32_t i = moves ? 0 : count; i < 2 * count; i++) {
        index = r->changed[i % count];
        get_carried(r, index, r->scratch);
        before = count_refs(r, r->scratch);
        after = r->folded[index] & DESTROYED ? 0
            : count_refs(r, get_work(r, index));
        if (r->folded[index] & DROPPED || (moves && (i < count)
            == (after > before)))
            continue;
        if (after > before && after - before > r->ref_free_after)
            r->folded[index] |= DROPPED | SHORT_REFS;
        else
            r->ref_free_after += before - after;
    }
}

static void fold_doomed(storage_t *r)
{
    uint32_t index;
    bool cut = BRIDGE_CUT(doom_husk);
    bool husk;

    for (uint32_t i = 0; i < r->doomed_count; i++) {
        index = r->doomed[i];
        husk = is_husk(r, index);
        bits_clear(r->doom_bits, index);
        begin_entity(r, index);
        fold_husk(r, index);
        r->folded[index] |= (uint8_t)((cut & husk) * DESTROYED);
    }
    r->doomed_count = 0;
}

void storage_doom(storage_t *r)
{
    while (r->doomed_count) {
        fold_doomed(r);
        reserve_all(r);
        tell_all(r);
        storage_doom_changed(r);
        place_all(r);
        storage_settle_refs(r, false);
        storage_clear_left(r);
        forget_all(r);
    }
}
