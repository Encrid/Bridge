/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"

static uint32_t find_index(uint32_t slot, uint32_t a, uint32_t b)
{
    uint32_t kind = acc_get_own_32(BRIDGE_HEADER(kind) + slot * 4u);

    if (kind == BRIDGE_TABLE || kind == BRIDGE_TOGGLE)
        return ((uint32_t)acc_get_entity(a, b));
    return (kind == BRIDGE_SINGLETON ? 0 : a);
}

static uint32_t find_field(uint32_t record, uint32_t field)
{
    uint32_t count = acc_get_shared_32(record);
    uint32_t k = 0;
    uint32_t fields = record + (uint32_t)sizeof(bridge_list_record_t);

    while (k < count && acc_get_shared_32(fields + 16u * k) != field)
        k++;
    if (k == count)
        acc_trap();
    return (k);
}

acc_list_t acc_get_list(uint32_t slot, uint32_t a, uint32_t b, uint32_t field)
{
    uint32_t cell = acc_get_cell(slot, a, b, field, 8u, 0u);
    uint32_t record = acc_get_own_32(BRIDGE_HEADER(lists) + slot * 4u);
    uint32_t k = record ? find_field(record, field) : 0;
    uint32_t entry = record ? acc_get_shared_32(record + 4u) + 8u
        * (find_index(slot, a, b) * acc_get_shared_32(record) + k) : 0;
    acc_list_t l = { 0, acc_get_shared_32(cell + 4u), 0, 0 };

    if (!record)
        acc_trap();
    l.items = acc_get_shared_32(entry);
    l.room = acc_get_shared_32(entry + 4u);
    l.item = acc_get_shared_32(record + 12u + 16u * k);
    l.count = l.count < l.room ? l.count : l.room;
    if (!l.items)
        l.items = cell + (uint32_t)sizeof(bridge_items_t);
    else if (l.items < BRIDGE_HEADER(heap_lo) || (uint64_t)l.items
        + (uint64_t)l.room * l.item > BRIDGE_HEADER(heap_hi))
        acc_trap();
    return (l);
}

uint32_t acc_get_item_32(const acc_list_t *l, uint32_t i)
{
    if (i >= l->count)
        acc_trap();
    return (acc_get_shared_32(l->items + i * l->item));
}
