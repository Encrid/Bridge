/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "storage_layout.h"
#include "storage_make.h"
#include "storage_saved.h"

static bool is_same(const storage_t *r, const storage_saved_t *s, uint32_t t)
{
    return (t < s->was.table_high && s->tables[t].live
        && set_is_same(r, get_set(r, t), s->sets + (size_t)t * r->words));
}

static void free_made(storage_t *r, const storage_saved_t *s)
{
    for (uint32_t t = 1; t < r->table_high; t++)
        if (r->tables[t].live && !is_same(r, s, t))
            free_table(r, t);
}

static void put_tables(storage_t *r, const storage_saved_t *s)
{
    uint32_t high = s->was.table_high;
    bool gone;

    memcpy(r->sets, s->sets, 8u * (size_t)high * r->words);
    memcpy(r->table_next, s->next, 4u * (size_t)high);
    for (uint32_t t = high; t < r->table_high; t++)
        r->tables[t] = (table_t){};
    for (uint32_t t = 1; t < high; t++) {
        gone = s->tables[t].live && !r->tables[t].live;
        r->tables[t] = s->tables[t];
        if (!gone)
            continue;
        name_table(r, t);
        list_table(r, t);
    }
}

static void put_blocks(storage_t *r, const storage_saved_t *s)
{
    size_t columns = 4u * (size_t)r->type_room;
    const uint8_t *at = s->blocks;
    saved_block_t block;

    while (at && at < s->blocks + s->blocks_len) {
        memcpy(&block, at, sizeof(block));
        at += sizeof(block);
        memcpy(get_columns(r, block.t), at, columns);
        at += columns;
        memcpy(r->w->shared + r->tables[block.t].block, at, block.len);
        at += block.len;
        if (r->tables[block.t].set)
            reseat_set(r, block.t);
    }
}

void storage_put_back(storage_t *r, const storage_saved_t *s)
{
    uint32_t dirty;

    free_made(r, s);
    dirty = r->dirty_count - s->was.dirty_count;
    put_tables(r, s);
    memcpy(s->space.gaps, s->gaps, s->space.count * sizeof(*s->gaps));
    r->w->column_space = s->space;
    *r = s->was;
    r->dirty_count += dirty * (uint32_t)BRIDGE_CUT(new_tables);
    put_blocks(r, s);
}
