/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"

static void put_padded(image_out_t *o, const uint8_t *bytes, uint64_t n)
{
    image_put(o, bytes, n);
    image_put_zero(o, (8u - n % 8u) % 8u);
}

static void put_direct(const storage_t *r, const storage_type_t *type,
    image_out_t *o)
{
    const uint64_t *given = r->given + (size_t)type->slot * r->bit_words;

    if (storage_image_cell_part(r, 2u * type->id, r->high, o))
        return;
    storage_image_bits(o, given, 0, r->high);
    put_padded(o, r->w->shared + type->cells + COLUMN,
        (uint64_t)type->size * r->high);
}

static void put_lists(const storage_t *r, const storage_type_t *type,
    image_out_t *o)
{
    const bridge_list_record_t *record = (const void *)(r->w->shared
        + type->list_record);
    uint32_t holders = type->kept == BRIDGE_SINGLETON ? 1 : r->high;

    if (storage_image_cell_part(r, 2u * type->id + 1u, holders, o))
        return;
    put_padded(o, r->w->shared + record->cells,
        (uint64_t)holders * type->list_count * sizeof(bridge_list_cell_t));
}

static void put_type(const storage_t *r, const storage_type_t *type,
    image_out_t *o)
{
    image_put_u32(o, type->cells);
    image_put_u32(o, type->list_record);
    if (type->kept == BRIDGE_DIRECT_INDEXED)
        put_direct(r, type, o);
    if (type->kept == BRIDGE_SINGLETON) {
        image_put_u32(o, type->set);
        image_put_u32(o, 0);
        if (type->set)
            put_padded(o, r->w->shared + type->cells, type->size);
    }
    if (type->list_count)
        put_lists(r, type, o);
}

void storage_image_cells(const storage_t *r, image_out_t *o)
{
    if (o->delta) {
        image_put_u32(o, storage_image_parted(r, o));
        image_put_u32(o, 0);
    }
    for (uint32_t id = 0; id < r->type_room; id++)
        if (r->types[id])
            put_type(r, r->types[id], o);
}
