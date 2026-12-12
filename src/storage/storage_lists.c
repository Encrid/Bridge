/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "storage_list.h"

void storage_set_lists(storage_t *r, storage_type_t *type,
    const storage_lists_t *lists)
{
    type->lists = lists->at;
    type->list_count = lists->count;
    r->list_types += lists->count != 0;
}

const storage_list_t *storage_find_list(const storage_type_t *type,
    uint32_t at)
{
    uint32_t k = 0;

    while (type->lists[k].at != at)
        k++;
    return (&type->lists[k]);
}

void storage_forget_fields(storage_t *r, storage_type_t *type)
{
    free(type->ref_at);
    type->ref_at = nullptr;
    if (type->list_count) {
        heap_doom_type(&r->w->heap, type->id);
        r->list_types--;
    }
    free(type->lists);
    type->lists = nullptr;
    type->list_count = 0;
}

void storage_doom_lists(storage_t *r, uint64_t id,
    const storage_type_t *type, uint32_t value)
{
    bridge_items_t head;

    for (uint32_t k = 0; k < type->list_count; k++) {
        head = read_head(r, value, &type->lists[k]);
        if (head.at)
            heap_doom(&r->w->heap, head.at, owner_of(id, type));
    }
}
