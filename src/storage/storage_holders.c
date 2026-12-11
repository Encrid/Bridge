/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_ref.h"

void storage_set_refs(storage_t *r, storage_type_t *type,
    const storage_refs_t *refs)
{
    type->ref_at = refs->at;
    type->ref_count = refs->count;
    type->keep_count = refs->keeps;
    if (refs->count)
        set_put(r->ref_types, type->id);
}

uint32_t storage_holds_refs(const storage_type_t *type)
{
    return (type->ref_count);
}

static uint32_t walk_holders(const storage_t *r, const storage_holders_t *h,
    uint64_t *out)
{
    uint32_t index = (uint32_t)h->target;
    uint32_t e = index < r->w->entities ? r->by_target[index] : 0;
    const storage_ref_t *ref;
    uint32_t count = 0;

    for (; e; e = ref->t_next) {
        ref = &r->refs[e];
        if (ref->target != h->target || ref->type != h->type->id)
            continue;
        if (out)
            out[count] = get_holder_id(r, ref->holder);
        count++;
    }
    return (count);
}

uint32_t storage_list_holders(const storage_t *r, const storage_holders_t *h)
{
    uint32_t count = walk_holders(r, h, nullptr);

    if (count && count <= h->room)
        (void)walk_holders(r, h, h->out);
    return (count);
}

bool storage_has_type(const storage_t *r, uint64_t id,
    const storage_type_t *type)
{
    uint32_t index = (uint32_t)id;
    uint32_t t;

    if (!is_alive(r, id) || type->kept == BRIDGE_SINGLETON)
        return (false);
    if (type->kept == BRIDGE_SPARSE_SET)
        return (get_where(r, type->slot)[index] != 0);
    if (type->kept == BRIDGE_DIRECT_INDEXED)
        return (set_has(get_given(r, type->slot), index));
    t = r->index[index].table;
    return (t && set_has(get_set(r, t), type->id));
}
