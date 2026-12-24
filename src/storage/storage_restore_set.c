/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_layout.h"
#include "storage_read.h"
#include "storage_stamp.h"

static bool is_set_fit(const storage_t *r, const uint64_t *set)
{
    const storage_type_t *type;
    uint32_t count = 0;
    uint32_t sparse = 0;

    for (uint32_t id = 0; id < r->type_room; id++) {
        type = r->types[id];
        if (!set_has(set, id))
            continue;
        count++;
        if (!type || (type->kept != BRIDGE_TABLE
            && type->kept != BRIDGE_TOGGLE
            && type->kept != BRIDGE_SPARSE_SET))
            return (false);
        sparse += type->kept == BRIDGE_SPARSE_SET;
    }
    return (!sparse || count == 1);
}

static bool is_block_fit(const storage_t *r, const uint64_t *set,
    uint32_t room, uint32_t block)
{
    const bridge_world_t *w = r->w;
    uint64_t len;

    if (!room)
        return (!block);
    len = lay_out((storage_t *)r, set, room);
    return (block >= w->columns && (block - w->columns) % COLUMN == 0
        && (uint64_t)block + len <= (uint64_t)w->columns + w->columns_len);
}

static void read_stamps(storage_t *r, image_in_t *in, uint32_t t)
{
    walk_t walk = walk_set(r->scratch);
    uint32_t id = walk_next(r, &walk);
    uint32_t stamp;

    while (id < r->type_room) {
        stamp = image_u32(in);
        if (in->write)
            *get_stamp(r, t, id) = stamp;
        id = walk_next(r, &walk);
    }
}

void storage_restore_set(storage_t *r, image_in_t *in, uint32_t t,
    const table_t *tab)
{
    const uint8_t *at = image_take(in, 8ull * r->words);

    if (!at)
        return;
    memcpy(r->scratch, at, 8u * r->words);
    if (!image_check(in, is_set_fit(r, r->scratch), "a table holds a type "
        "that no table can hold"))
        return;
    if (!image_check(in, is_block_fit(r, r->scratch, tab->room, tab->block),
        "a table block is outside [budget] columns"))
        return;
    if (in->write)
        memcpy(r->sets + (size_t)t * r->words, r->scratch, 8u * r->words);
    if (r->stamps)
        read_stamps(r, in, t);
}
