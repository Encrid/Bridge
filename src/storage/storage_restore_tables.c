/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_read.h"
#include "storage_stamp.h"

static void clear_table(storage_t *r, uint32_t t)
{
    r->tables[t] = (table_t){};
    r->table_next[t] = 0;
    memset(r->sets + (size_t)t * r->words, 0, 8u * r->words);
    memset(r->columns + (size_t)t * r->type_room, 0, 4u * r->type_room);
    forget_marks(r, t);
    if (r->row_stamps)
        r->row_stamps[t] = 0;
}

static bool is_table_fit(const table_t *tab, uint32_t flags, uint32_t next,
    uint32_t high)
{
    if (flags > 7u || tab->keep_prev >= high || tab->keep_next >= high)
        return (false);
    if (tab->kept && (!tab->live || !tab->named || tab->room))
        return (false);
    if (tab->live)
        return (tab->rows <= tab->room && !next && (tab->rows || tab->kept));
    return (!tab->rows && !tab->room && !tab->block && !tab->named
        && next < high);
}

static void read_table(storage_t *r, image_in_t *in, uint32_t t,
    uint32_t high)
{
    uint32_t v[9];
    table_t tab;

    for (uint32_t i = 0; i < 9; i++)
        v[i] = i < 8 || r->row_stamps ? image_u32(in) : 0;
    tab = (table_t){ .live = v[0] & 1u, .named = v[0] >> 1 & 1u,
        .kept = v[0] >> 2 & 1u, .rows = v[1], .room = v[2], .block = v[3],
        .emptied = v[4], .keep_prev = v[5], .keep_next = v[6] };
    if (!image_check(in, is_table_fit(&tab, v[0], v[7], high), "a table "
        "breaks a rule of the tables"))
        return;
    if (in->write) {
        clear_table(r, t);
        r->tables[t] = tab;
        r->table_next[t] = v[7];
        if (r->row_stamps)
            r->row_stamps[t] = v[8];
    }
    if (tab.live)
        storage_restore_set(r, in, t, &tab);
}

static void read_sets(storage_t *r, image_in_t *in)
{
    uint32_t stamp;

    for (uint32_t id = 0; r->stamps && id < r->type_room; id++) {
        if (!r->types[id] || r->types[id]->kept != BRIDGE_SPARSE_SET)
            continue;
        stamp = image_u32(in);
        if (in->write)
            *get_stamp(r, 0, id) = stamp;
    }
}

void storage_restore_tables(storage_t *r, image_in_t *in)
{
    uint32_t high = image_u32(in);
    uint32_t head = image_u32(in);
    uint32_t keep_head = image_u32(in);
    uint32_t keep_tail = image_u32(in);

    if (!image_check(in, high >= 1u && high <= r->table_room + 1u
        && head < high && keep_head < high && keep_tail < high,
        "its tables are more than [budget] tables"))
        return;
    read_sets(r, in);
    for (uint32_t t = 1; t < high && !in->why; t++)
        read_table(r, in, t, high);
    if (!in->write)
        return;
    for (uint32_t t = high; t <= r->table_room; t++)
        clear_table(r, t);
    r->table_high = high;
    r->table_free = head;
    r->keep_head = keep_head;
    r->keep_tail = keep_tail;
}
