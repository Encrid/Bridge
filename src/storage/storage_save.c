/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "storage_reach.h"
#include "storage_saved.h"
#include "storage_view.h"

bool storage_save_tables(const storage_t *r, storage_saved_t *s)
{
    const region_t *space = &r->w->column_space;
    size_t n = r->table_high;
    size_t gaps = space->count * sizeof(*s->gaps);
    uint8_t *at = malloc(n * (sizeof(*s->tables) + 8u * r->words + 4u) + gaps
        + 8u);

    *s = (storage_saved_t){ .was = *r, .space = *space };
    if (!at)
        return (false);
    s->sets = (uint64_t *)(void *)at;
    s->gaps = (range_t *)(void *)(s->sets + n * r->words);
    s->tables = (table_t *)(void *)(s->gaps + space->count);
    s->next = (uint32_t *)(void *)(s->tables + n);
    memcpy(s->sets, r->sets, 8u * n * r->words);
    memcpy(s->gaps, space->gaps, gaps);
    memcpy(s->tables, r->tables, n * sizeof(*s->tables));
    memcpy(s->next, r->table_next, 4u * n);
    return (true);
}

static bool may_grow(const storage_t *r, uint32_t t)
{
    return (r->tables[t].incoming && r->tables[t].block);
}

static uint8_t *copy_block(const storage_t *r, uint32_t t, uint8_t *at)
{
    const table_t *tab = &r->tables[t];
    saved_block_t block = { t, tab->block_len };
    size_t columns = 4u * (size_t)r->type_room;
    size_t who = 8u * (size_t)tab->rows;

    memcpy(at, &block, sizeof(block));
    memcpy(at + sizeof(block), get_columns(r, t), columns);
    memcpy(at + sizeof(block) + columns, r->w->shared + tab->block,
        block.len);
    at += sizeof(block) + columns + block.len;
    memcpy(at, get_who(r, tab), who);
    return (at + who);
}

bool storage_save_blocks(const storage_t *r, storage_saved_t *s)
{
    uint64_t each = sizeof(saved_block_t) + 4ull * r->type_room;
    uint64_t len = 0;
    uint8_t *at;

    for (uint32_t t = 1; t < s->was.table_high; t++)
        if (may_grow(r, t))
            len += each + r->tables[t].block_len + 8ull * r->tables[t].rows;
    s->blocks = malloc((size_t)len + 1u);
    if (!s->blocks)
        return (false);
    s->blocks_len = len;
    at = s->blocks;
    for (uint32_t t = 1; t < s->was.table_high; t++)
        if (may_grow(r, t))
            at = copy_block(r, t, at);
    return (true);
}

void storage_forget_saved(storage_saved_t *s)
{
    free(s->sets);
    free(s->marks);
    free(s->blocks);
    s->sets = nullptr;
    s->marks = nullptr;
    s->blocks = nullptr;
}
