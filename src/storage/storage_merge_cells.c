/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_delta.h"
#include "storage_marks.h"

static uint64_t get_bits_bytes(uint32_t holders, bool toggle)
{
    return (toggle ? 8ull * ((holders + 63u) / 64u) : 0);
}

static void merge_slot(delta_merge_t *m, uint32_t size, bool toggle,
    const uint32_t *holders)
{
    uint64_t bits = get_bits_bytes(holders[0], toggle);
    const uint8_t *base = image_take(m->b, bits
        + mark_align((uint64_t)size * holders[0]));
    uint32_t part = image_u32(m->d);

    m->runs = image_u32(m->d);
    if (!image_check(m->d, part < 2u && (part || !m->runs) && (!part
        || base), "a part of the cells of the delta is not 0 or 1, holds "
        "runs when whole, or has no cells in the image"))
        return;
    if (!part) {
        delta_copy(m->d, m->o, get_bits_bytes(holders[1], toggle)
            + mark_align((uint64_t)size * holders[1]));
        return;
    }
    m->was = holders[0];
    m->rows = holders[1];
    if (toggle)
        storage_merge_bits(m, base, size);
    storage_merge_bytes(m, base + bits, size, toggle);
}

static void merge_single(delta_merge_t *m, uint32_t size)
{
    const uint8_t *was = delta_at(m->b, m->b->pos, 8);
    const uint8_t *set = delta_at(m->d, m->d->pos, 8);
    uint32_t v[2] = {};

    if (!was || !set) {
        (void)image_refuse(m->d, "a singleton of the delta is cut short");
        return;
    }
    memcpy(&v[0], was, 4);
    memcpy(&v[1], set, 4);
    (void)image_take(m->b, 8u + (v[0] ? mark_align(size) : 0));
    delta_copy(m->d, m->o, 8u + (v[1] ? mark_align(size) : 0));
}

static void merge_type(delta_merge_t *m, const storage_type_t *type)
{
    uint32_t holders[2] = { m->had, m->top };

    delta_copy(m->d, m->o, 8);
    (void)image_take(m->b, 8);
    if (type->kept == BRIDGE_DIRECT_INDEXED)
        merge_slot(m, type->size, true, holders);
    if (type->kept == BRIDGE_SINGLETON) {
        merge_single(m, type->size);
        holders[0] = 1;
        holders[1] = 1;
    }
    if (type->list_count && !m->d->why)
        merge_slot(m, type->list_count * (uint32_t)sizeof(
            bridge_list_cell_t), false, holders);
}

void storage_merge_cells(delta_merge_t *m)
{
    uint32_t parted = image_u32(m->d);

    if (!image_check(m->d, parted < 2u && !image_u32(m->d), "the head of "
        "the cells of the delta is not 0 or 1, then 0"))
        return;
    if (!parted) {
        delta_copy(m->d, m->o, m->d->end - m->d->pos);
        return;
    }
    for (uint32_t id = 0; id < m->r->type_room && !m->d->why; id++) {
        if (m->r->types[id])
            merge_type(m, m->r->types[id]);
    }
}
