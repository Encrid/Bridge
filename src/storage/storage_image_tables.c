/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"
#include "storage_sets.h"
#include "storage_row_stamp.h"
#include "storage_walk.h"

static uint32_t get_flags(const table_t *tab)
{
    return ((uint32_t)tab->live | (uint32_t)tab->named << 1
        | (uint32_t)tab->kept << 2);
}

static void put_stamps(const storage_t *r, uint32_t t, image_out_t *o)
{
    walk_t walk = walk_set(get_set(r, t));
    uint32_t id = walk_next(r, &walk);

    while (id < r->type_room) {
        image_put_u32(o, *get_stamp(r, t, id));
        id = walk_next(r, &walk);
    }
}

static void put_sets(const storage_t *r, image_out_t *o)
{
    uint32_t sets = r->set_room - storage_count_free_sets(r);

    if (r->stamps && sets)
        image_put_u32(o, IMAGE_SETS - sets);
    for (uint32_t id = 0; r->stamps && id < r->type_room; id++)
        if (r->types[id] && r->types[id]->kept == BRIDGE_SPARSE_SET)
            image_put_u32(o, *get_stamp(r, 0, id));
}

static void put_table(const storage_t *r, uint32_t t, image_out_t *o)
{
    const table_t *tab = &r->tables[t];

    image_put_u32(o, get_flags(tab));
    image_put_u32(o, tab->live ? tab->rows : 0);
    image_put_u32(o, tab->live ? tab->room : 0);
    image_put_u32(o, tab->live ? tab->block : 0);
    image_put_u32(o, tab->kept ? tab->emptied : 0);
    image_put_u32(o, tab->kept ? tab->keep_prev : 0);
    image_put_u32(o, tab->kept ? tab->keep_next : 0);
    image_put_u32(o, tab->live ? 0 : r->table_next[t]);
    if (r->row_stamps)
        image_put_u32(o, r->row_stamps[t]);
    if (!tab->live)
        return;
    image_put(o, get_set(r, t), 8ull * r->words);
    if (r->stamps)
        put_stamps(r, t, o);
}

void storage_image_tables(const storage_t *r, image_out_t *o)
{
    put_sets(r, o);
    image_put_u32(o, r->table_high);
    image_put_u32(o, r->table_free);
    image_put_u32(o, r->keep_head);
    image_put_u32(o, r->keep_tail);
    for (uint32_t t = 1; t < r->table_high; t++)
        put_table(r, t, o);
}
