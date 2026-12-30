/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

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

void storage_put_record(storage_t *r, const storage_type_t *type)
{
    bridge_list_record_t *record = (void *)(r->w->shared
        + type->list_record);
    bridge_list_field_t *field = (bridge_list_field_t *)(record + 1);

    if (!type->list_count)
        return;
    record->count = type->list_count;
    record->cells = type->list_record + (uint32_t)sizeof(*record)
        + type->list_count * (uint32_t)sizeof(*field);
    for (uint32_t k = 0; k < type->list_count; k++)
        field[k] = (bridge_list_field_t){ type->lists[k].at,
            type->lists[k].item, type->lists[k].room, 0 };
}
