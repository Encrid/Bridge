/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_carried.h"
#include "storage_fold.h"
#include "storage_list.h"
#include "storage_value.h"
#include "storage_walk.h"

void storage_doom_gone(storage_t *r, uint32_t index, const uint64_t *before,
    const uint64_t *after)
{
    walk_t walk = walk_set(before);
    uint32_t id = walk_next(r, &walk);
    const storage_type_t *type;

    while (id < r->type_room) {
        type = r->types[id];
        if (type->list_count && (!after || !set_has(after, id)))
            storage_doom_lists(r, id_of(r, index), type);
        id = walk_next(r, &walk);
    }
}

void storage_doom_seated(storage_t *r, uint32_t index)
{
    bool cut = (r->folded[index] & CLONED) != 0;

    cut &= BRIDGE_CUT(clone_seated);
    if ((!r->list_types) | cut)
        return;
    get_carried(r, index, r->before);
    storage_doom_gone(r, index, r->before, r->folded[index] & DESTROYED
        ? nullptr : get_work(r, index));
}

void storage_doom_changed(storage_t *r)
{
    uint32_t index;

    for (uint32_t i = 0; r->list_types && i < r->changed_count; i++) {
        index = r->changed[i];
        if (!(r->folded[index] & (DROPPED | CLONED)))
            storage_doom_seated(r, index);
    }
}

void storage_doom_type(storage_t *r, const storage_type_t *type)
{
    uint32_t cells = type->list_count * !BRIDGE_CUT(storage_drop_lists);

    if (!cells)
        return;
    if (type->kept != BRIDGE_SINGLETON)
        cells *= r->w->entities;
    stamp_cells(r, type->id, 1);
    heap_doom_type(&r->w->heap, type->id);
    memset(get_list_cell(r, type, 0, 0), 0, (size_t)cells
        * sizeof(bridge_list_cell_t));
}
