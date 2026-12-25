/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_read.h"

void storage_restore_one(storage_t *r, image_in_t *in, storage_type_t *type)
{
    uint32_t set = image_u32(in);

    image_pad(in, 4);
    if (!image_check(in, set <= 1u, "a flag is neither 0 nor 1"))
        return;
    if (in->write)
        type->set = set;
    if (!set)
        return;
    image_get(in, r->w->shared + type->cells, type->size);
    image_pad(in, (8u - type->size % 8u) % 8u);
}

void storage_restore_lists(storage_t *r, image_in_t *in,
    const storage_type_t *type)
{
    uint64_t holders = type->kept == BRIDGE_SINGLETON ? 1 : in->high;
    uint64_t all = type->kept == BRIDGE_SINGLETON ? 1 : r->w->entities;
    uint64_t len = holders * type->list_count * sizeof(bridge_list_cell_t);
    uint8_t *cells = r->w->shared + type->list_record
        + sizeof(bridge_list_record_t)
        + type->list_count * sizeof(bridge_list_field_t);

    image_get(in, cells, len);
    image_pad(in, (8u - len % 8u) % 8u);
    if (in->write)
        memset(cells + len, 0, (size_t)(all * type->list_count
            * sizeof(bridge_list_cell_t) - len));
}
