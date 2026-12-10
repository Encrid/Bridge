/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "hash.h"
#include "storage.h"
#include "storage_inside.h"

void storage_validate_cells(storage_t *r, storage_changed_fn_t fn,
    void *ctx)
{
    storage_type_t *type;
    uint64_t h;

    for (uint32_t id = 0; id < r->type_room; id++) {
        type = r->types[id];
        if (!type || (type->kept != BRIDGE_DIRECT_INDEXED
            && type->kept != BRIDGE_SINGLETON))
            continue;
        h = hash_fnv1a(r->w->shared + type->cells, type->cells_len);
        if (h != type->cell_hash && fn)
            fn(ctx, type);
        type->cell_hash = h;
    }
}
