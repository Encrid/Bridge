/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "storage_layout.h"
#include "storage_saved.h"
#include "storage_view.h"

static const uint8_t *take(void *to, const uint8_t *at, size_t len)
{
    memcpy(to, at, len);
    return (at + len);
}

static const uint8_t *put_block(storage_t *r, const uint8_t *at)
{
    saved_block_t block;
    const table_t *tab;
    size_t who;

    at = take(&block, at, sizeof(block));
    tab = &r->tables[block.t];
    who = 8u * (size_t)tab->rows;
    at = take(get_columns(r, block.t), at, 4u * (size_t)r->type_room);
    at = take(r->w->shared + tab->block, at, block.len);
    (void)take(get_who(r, tab), at, who * !BRIDGE_CUT(put_who));
    if (tab->set)
        reseat_set(r, block.t);
    return (at + who);
}

void storage_put_blocks(storage_t *r, const storage_saved_t *s)
{
    const uint8_t *at = s->blocks;

    for (uint32_t t = 1; t < r->table_high; t++)
        if (!r->tables[t].block)
            memset(get_columns(r, t), 0, 4u * r->type_room);
    while (at && at < s->blocks + s->blocks_len)
        at = put_block(r, at);
}
