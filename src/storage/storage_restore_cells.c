/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_reach.h"
#include "storage_read.h"

static bool is_place_fit(const storage_t *r, uint32_t place, uint32_t len)
{
    const bridge_world_t *w = r->w;

    if (!len)
        return (!place);
    return (place >= w->columns && (place - w->columns) % COLUMN == 0
        && (uint64_t)place + len <= (uint64_t)w->columns + w->columns_len);
}

static void put_record(storage_t *r, const storage_type_t *type)
{
    bridge_list_record_t *record = (void *)(r->w->shared
        + type->list_record);
    bridge_list_field_t *field = (bridge_list_field_t *)(record + 1);
    uint32_t bits = r->w->direct + (uint32_t)(8ull * type->slot
        * r->bit_words);

    if (type->kept == BRIDGE_DIRECT_INDEXED)
        memcpy(r->w->shared + type->cells, &bits, 4);
    if (!type->list_count)
        return;
    record->count = type->list_count;
    record->cells = type->list_record + (uint32_t)sizeof(*record)
        + type->list_count * (uint32_t)sizeof(*field);
    for (uint32_t k = 0; k < type->list_count; k++)
        field[k] = (bridge_list_field_t){ type->lists[k].at,
            type->lists[k].item, type->lists[k].room, 0 };
}

static void read_direct(storage_t *r, image_in_t *in,
    const storage_type_t *type)
{
    uint64_t len = (uint64_t)type->size * in->high;
    uint8_t *cells = r->w->shared + type->cells + COLUMN;
    uint32_t words = (in->high + 63u) / 64u;

    image_bits(in, get_given(r, type->slot), in->high);
    image_get(in, cells, len);
    image_pad(in, (8u - len % 8u) % 8u);
    if (!in->write)
        return;
    memset(get_given(r, type->slot) + words, 0, 8u * (r->bit_words - words));
    memset(cells + len, 0, (size_t)type->size * r->w->entities - len);
}

static void read_type(storage_t *r, image_in_t *in, storage_type_t *type)
{
    uint32_t cells = image_u32(in);
    uint32_t record = image_u32(in);

    if (!image_check(in, is_place_fit(r, cells, type->cells_len)
        && is_place_fit(r, record, type->list_len), "the cells of a type "
        "are outside [budget] columns"))
        return;
    if (in->write) {
        type->cells = cells;
        type->list_record = record;
        put_record(r, type);
    }
    if (type->kept == BRIDGE_DIRECT_INDEXED)
        read_direct(r, in, type);
    if (type->kept == BRIDGE_SINGLETON)
        storage_restore_one(r, in, type);
    if (type->list_count && !in->why)
        storage_restore_lists(r, in, type);
}

void storage_restore_cells(storage_t *r, image_in_t *in)
{
    for (uint32_t id = 0; id < r->type_room && !in->why; id++)
        if (r->types[id])
            read_type(r, in, r->types[id]);
}
