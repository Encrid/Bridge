/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bits.h"
#include "storage_stamp.h"

int storage_claim(storage_t *r, uint64_t id)
{
    uint32_t index = (uint32_t)id;
    uint32_t generation = (uint32_t)(id >> 32);

    if (!r->ranged || index >= r->w->entities || !bits_has(r->ranged, index))
        return (1);
    if (!generation || generation >= DEAD)
        return (2);
    if (!bits_has(r->spare, index))
        return (3);
    bits_clear(r->spare, index);
    stamp_page(r, index);
    return (0);
}

void storage_unclaim(storage_t *r, uint64_t id)
{
    bits_set(r->spare, (uint32_t)id);
    stamp_page(r, (uint32_t)id);
}

void storage_place(storage_t *r, uint64_t id)
{
    uint32_t index = (uint32_t)id;

    r->index[index] = (bridge_entity_t){ 0, 0, (uint32_t)(id >> 32) };
    r->w->index[index] = r->index[index];
    stamp_page(r, index);
}

uint64_t storage_id_of(const storage_t *r, uint32_t index)
{
    return ((uint64_t)r->index[index].generation << 32 | index);
}
