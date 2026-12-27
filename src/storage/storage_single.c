/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_list.h"
#include "storage_ref.h"
#include "storage_unload.h"

static void end_kept(storage_t *r, const storage_type_t *type,
    const bridge_list_cell_t *was)
{
    for (uint32_t k = 0; k < type->list_count; k++)
        if (was[k].at * !BRIDGE_CUT(storage_seed_ends))
            heap_doom(&r->w->heap, was[k].at);
}

static void put_back(storage_t *r, storage_type_t *type,
    const single_kept_t *kept)
{
    bridge_list_cell_t *cell;

    for (uint32_t k = 0; k < type->list_count; k++) {
        cell = get_list_cell(r, type, 0, k);
        if (cell->at)
            heap_give_back(&r->w->heap, cell->at);
        *cell = kept->cells[k];
    }
    memcpy(r->w->shared + type->cells, kept->row, type->size);
    type->set = kept->set & !BRIDGE_CUT(storage_seed_back);
}

static void keep(storage_t *r, const storage_type_t *type,
    single_kept_t *kept)
{
    kept->set = type->set;
    memcpy(kept->row, r->w->shared + type->cells, type->size);
    for (uint32_t k = 0; k < type->list_count; k++)
        kept->cells[k] = *get_list_cell(r, type, 0, k);
}

static void tell_given(storage_t *r, const storage_type_t *type)
{
    uint64_t *set = r->scratch;

    if (!BRIDGE_CUT(given_before))
        set_copy(r, set, r->before);
    set_put(set, type->id);
    set_clear(r, r->masked);
    set_put(r->masked, type->id);
    tell_observers(r, &(seen_t){ 0, r->before, set, r->masked });
}

enum storage_given storage_give_single(storage_t *r, storage_type_t *type,
    const void *bytes, single_kept_t *kept)
{
    list_at_t at = { r, type->cells, owner_of(0, type) };
    uint32_t added = type->set || !r->refs ? 0 : type->ref_count;

    if ((added > r->w->references - r->ref_used)
        & !BRIDGE_CUT(storage_seed_room))
        return (STORAGE_NO_REFS);
    keep(r, type, kept);
    get_carried(r, 0, r->before);
    set_single(r, type, true);
    memcpy(r->w->shared + type->cells, bytes, type->size);
    if (storage_put_lists(&at, type, bytes)) {
        put_back(r, type, kept);
        return (STORAGE_NO_HEAP);
    }
    end_kept(r, type, kept->cells);
    storage_settle_single(r, added);
    tell_given(r, type);
    return (STORAGE_GIVEN);
}
