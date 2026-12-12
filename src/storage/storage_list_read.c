/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_list.h"
#include "storage_tell.h"

int64_t storage_read_list(const storage_t *r, const storage_type_t *type,
    const bridge_list_ref_t *ref, storage_list_view_t *view)
{
    bool single = type->kept == BRIDGE_SINGLETON;
    uint32_t value = 0;
    uint32_t k = 0;
    list_head_t head;

    if (single ? ref->id == 0 : is_alive(r, ref->id))
        value = get_value(r, (uint32_t)ref->id, type);
    while (k < type->list_count && type->lists[k].at != ref->field)
        k++;
    if (!value || k == type->list_count)
        return (-1);
    head = read_head(&(list_at_t){ (storage_t *)(uintptr_t)r, value,
        owner_of(ref->id, type) }, &type->lists[k]);
    view->items = r->w->shared + (head.at ? head.at : value + ref->field
        + ITEMS);
    view->room = head.room;
    return (head.count);
}
