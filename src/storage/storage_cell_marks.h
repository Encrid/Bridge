/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_CELL_MARKS_H
    #define BRIDGE_SRC_STORAGE_CELL_MARKS_H

    #include "storage_inside.h"
    #include "storage_mark_cells.h"
    #include "storage_page.h"

typedef struct cell_mark {
    uint32_t holders;
    uint32_t born;
    uint32_t size;
    bool toggle;
    uint32_t *ticks;
    uint8_t *bytes;
} cell_mark_t;

static inline uint32_t cell_width(const cell_mark_t *c)
{
    return (c->size + (uint32_t)c->toggle);
}

static inline bool cell_source(const storage_t *r, uint32_t slot,
    mark_source_t *s, uint32_t *holders)
{
    const storage_type_t *type = r->types[slot / 2u];
    const bridge_list_record_t *record;

    if (!type || (slot % 2u ? !type->list_count
        : type->kept != BRIDGE_DIRECT_INDEXED))
        return (false);
    *holders = r->high;
    if (!(slot % 2u)) {
        *s = (mark_source_t){ r->w->shared + type->cells + COLUMN,
            r->given + (size_t)type->slot * r->bit_words, type->size, true };
        return (true);
    }
    record = (const void *)(r->w->shared + type->list_record);
    *s = (mark_source_t){ r->w->shared + record->cells, nullptr,
        type->list_count * (uint32_t)sizeof(bridge_list_cell_t), false };
    if (type->kept == BRIDGE_SINGLETON)
        *holders = 1;
    return (true);
}

static inline const cell_mark_t *get_cell_mark(const storage_t *r,
    uint32_t slot)
{
    if (!r->cell_marks || slot >= 2u * r->type_room)
        return (nullptr);
    return (r->cell_marks[slot]);
}

static inline uint64_t get_type_sum(const storage_t *r)
{
    uint64_t sum = 1469598103934665603ull;
    const storage_type_t *t;

    for (uint32_t id = 0; id < r->type_room; id++) {
        t = r->types[id];
        sum = (sum ^ (t ? (uint64_t)t->kept << 32 | t->size : 0))
            * 1099511628211ull;
        sum = (sum ^ (t ? (uint64_t)t->list_count << 32 | t->list_record
            : 0)) * 1099511628211ull;
    }
    return (sum);
}

bool storage_mark_cells(storage_t *r);

void storage_drop_cell_marks(storage_t *r);

#endif
