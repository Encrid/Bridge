/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_claim.h"
#include "bridge_cut.h"
#include "storage_bytes.h"
#include "storage_list.h"

bool storage_take_list_cells(storage_t *r, storage_type_t *type,
    uint32_t count)
{
    uint64_t holders = type->kept == BRIDGE_SINGLETON ? 1 : r->w->entities;
    uint64_t want = pad_column(sizeof(bridge_list_record_t) + (uint64_t)count
        * (sizeof(bridge_list_field_t) + holders * sizeof(bridge_list_cell_t)));
    uint8_t *block = nullptr;

    if (!count)
        return (true);
    if (want <= r->w->columns_len)
        block = block_column_regrow(r->w, nullptr, 0, (uint32_t)want);
    if (!block)
        return (false);
    memset(block, 0, (size_t)want);
    type->list_record = (uint32_t)(block - r->w->shared);
    type->list_len = (uint32_t)want;
    return (true);
}

void storage_set_lists(storage_t *r, storage_type_t *type,
    const storage_lists_t *lists)
{
    bridge_list_record_t *record = (void *)(r->w->shared
        + type->list_record);
    bridge_list_field_t *field = (bridge_list_field_t *)(record + 1);

    type->lists = lists->at;
    type->list_count = lists->count;
    r->list_types += lists->count != 0;
    if (!lists->count)
        return;
    record->count = lists->count;
    record->cells = type->list_record + (uint32_t)sizeof(*record)
        + lists->count * (uint32_t)sizeof(*field);
    for (uint32_t k = 0; k < lists->count; k++)
        field[k] = (bridge_list_field_t){ lists->at[k].at, lists->at[k].item,
            lists->at[k].room, 0 };
}

const storage_list_t *storage_find_list(const storage_type_t *type,
    uint32_t at)
{
    uint32_t k = 0;

    while (type->lists[k].at != at)
        k++;
    BRIDGE_CLAIM(k < type->list_count);
    return (&type->lists[k]);
}

void storage_forget_fields(storage_t *r, storage_type_t *type)
{
    free(type->ref_at);
    type->ref_at = nullptr;
    if (type->list_count) {
        if (!BRIDGE_CUT(type_texts))
            heap_doom_type(&r->w->heap, type->id);
        r->list_types--;
    }
    if (type->list_len)
        block_column_free(r->w, r->w->shared + type->list_record,
            type->list_len);
    free(type->lists);
    type->lists = nullptr;
    type->list_count = 0;
}

void storage_doom_lists(storage_t *r, uint64_t id,
    const storage_type_t *type)
{
    bridge_list_cell_t *cell;

    stamp_cells(r, type->id, 1);
    for (uint32_t k = 0; k < type->list_count; k++) {
        cell = get_list_cell(r, type, id, k);
        if (cell->at)
            heap_doom(&r->w->heap, cell->at);
        *cell = (bridge_list_cell_t){};
    }
}
