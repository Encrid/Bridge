/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_ref_close.h"
#include "storage_walk.h"

static void clear_type(storage_t *r, uint32_t holder,
    const storage_type_t *type)
{
    uint32_t to = get_value(r, holder, type);
    uint64_t *field;
    bool cleared = false;

    for (uint32_t k = 0; k < type->ref_count; k++) {
        field = ref_field(r, to, type->ref_at[k]);
        if (type->ref_at[k] & REF_CASCADE || !*field || is_alive(r, *field))
            continue;
        *field = 0;
        cleared = true;
    }
    if (cleared)
        stamp_type(r, r->index[holder].table, type, r->w->ticks);
}

static void clear_holder(storage_t *r, uint32_t holder)
{
    walk_t walk;
    uint32_t id;

    get_carried(r, holder, r->scratch);
    walk = walk_set(r->scratch);
    id = walk_next(r, &walk);
    while (id < r->type_room) {
        clear_type(r, holder, r->types[id]);
        id = walk_next(r, &walk);
    }
}

void storage_clear_left(storage_t *r)
{
    for (uint32_t i = 0; i < r->changed_count; i++)
        if (r->folded[r->changed[i]] & DROPPED)
            clear_holder(r, r->changed[i]);
}
