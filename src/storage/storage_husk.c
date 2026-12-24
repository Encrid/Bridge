/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_apply.h"
#include "storage_change.h"
#include "bridge_cut.h"
#include "storage_drop.h"
#include "storage_forget.h"
#include "storage_list.h"

void storage_let_keep(storage_t *r, const storage_type_t *type, bool keep,
    bool copied)
{
    set_write(r->husk_types, type->id, keep);
    set_write(get_uncopied(r), type->id, keep || !copied);
}

static void fold_carrier(storage_t *r, uint32_t index, void *ctx)
{
    const storage_type_t *type = ctx;

    begin_entity(r, index);
    set_take(get_work(r, index), type->id);
    fold_husk(r, index);
}

uint32_t storage_delete_carriers(storage_t *r, storage_type_t *type)
{
    storage_visit_carriers(r, type, fold_carrier, type);
    reserve_all(r);
    tell_all(r);
    if (r->list_types * !BRIDGE_CUT(storage_delete_lists))
        storage_doom_changed(r);
    place_all(r);
    storage_settle_refs(r);
    forget_all(r);
    storage_doom(r);
    return (storage_count_carriers(r, type));
}
