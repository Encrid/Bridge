/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage_plan.h"

static void list_parts(storage_t *r, storage_part_t parts[STORAGE_PARTS])
{
    const size_t tables = (size_t)r->table_room + 1;
    region_t *space = &r->w->column_space;
    const storage_part_t all[STORAGE_PARTS] = {
        { (void **)&r->sets, 8u * tables * r->words },
        { (void **)&space->gaps, space->room * sizeof(*space->gaps) },
        { (void **)&r->tables, tables * sizeof(*r->tables) },
        { (void **)&r->table_next, 4u * tables },
        { (void **)&r->dirty, 4u * tables },
        { (void **)&r->hash, 4u * (size_t)r->hash_room },
        { (void **)&r->set_table, 4u * ((size_t)r->set_room + 1) }
    };

    memcpy(parts, all, sizeof(all));
}

uint64_t storage_size_plan(const storage_t *r)
{
    storage_t of = *r;
    storage_part_t parts[STORAGE_PARTS];
    uint64_t size = 0;

    list_parts(&of, parts);
    for (uint32_t i = 0; i < STORAGE_PARTS; i++)
        size += parts[i].len;
    return ((size + 7u) & ~7ull);
}

void storage_open_plan(storage_t *r, storage_plan_t *p)
{
    storage_part_t parts[STORAGE_PARTS];
    uint8_t *at = p->room;

    p->was = *r;
    p->space = r->w->column_space;
    list_parts(r, parts);
    for (uint32_t i = 0; i < STORAGE_PARTS; i++) {
        memcpy(at, *parts[i].at, parts[i].len);
        *parts[i].at = at;
        at += parts[i].len;
    }
    r->plans = true;
    r->stamps = nullptr;
    r->row_stamps = nullptr;
    r->system_count = 0;
}

void storage_close_plan(storage_t *r, const storage_plan_t *p)
{
    r->w->column_space = p->space;
    *r = p->was;
}
