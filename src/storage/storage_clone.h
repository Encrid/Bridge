/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_CLONE_H
    #define BRIDGE_SRC_STORAGE_CLONE_H

    #include "storage_ref.h"

typedef struct {
    module_t *m;
    const uint8_t *pairs;
    uint32_t count;
    uint32_t word;
} clone_group_t;

static inline uint64_t map_id(const clone_group_t *g, uint64_t id)
{
    uint64_t pair[2];

    for (uint32_t i = 0; i < g->count; i++) {
        memcpy(pair, g->pairs + 16u * i, 16);
        if (pair[0] == id)
            return (pair[1]);
    }
    return (id);
}

static inline void copy_bit(storage_t *r, uint32_t from, uint32_t to,
    const storage_type_t *type)
{
    uint32_t t = r->index[from].table;
    uint32_t u = r->index[to].table;
    uint32_t column = get_columns(r, t)[type->id];
    uint32_t into = get_columns(r, u)[type->id];
    bool on = is_on(r, column, r->tables[t].room, r->index[from].row);

    turn_row(r, get_bits(into, r->tables[u].room), r->index[to].row, on);
}

static inline bool is_chained(const storage_t *r, uint64_t from)
{
    return ((r->folded[(uint32_t)from] & CLONED)
        && !BRIDGE_CUT(clone_chained));
}

void storage_place_group(storage_t *r, clone_group_t *g);

#endif
