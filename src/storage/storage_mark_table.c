/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "storage_marks.h"
#include "storage_bytes.h"
#include "storage_reach.h"
#include "storage_view.h"
#include "storage_walk.h"

static bool is_kept(const storage_type_t *type)
{
    return (type->size || type->kept == BRIDGE_TOGGLE);
}

static uint64_t get_mark_size(const storage_t *r, uint32_t t, uint32_t *count)
{
    walk_t walk = walk_set(get_set(r, t));
    uint32_t id = walk_next(r, &walk);
    uint64_t rows = r->tables[t].rows;
    uint64_t size = mark_align(sizeof(row_mark_t)) + 8ull * r->words
        + 8u * rows + mark_align(4u * rows);
    const storage_type_t *type;

    while (id < r->type_room) {
        type = r->types[id];
        if (is_kept(type)) {
            size += mark_align((type->size + 1ull) * rows);
            size += mark_align(4u * rows) + sizeof(row_mark_column_t);
            count[0]++;
        }
        id = walk_next(r, &walk);
    }
    return (size);
}

static uint8_t *fill_column(const storage_t *r, uint32_t t,
    row_mark_column_t *c, uint8_t *at)
{
    const table_t *tab = &r->tables[t];
    uint32_t column = get_columns(r, t)[c->id];
    const uint8_t *values = r->w->shared + column;
    const uint64_t *bits = (const void *)(r->w->shared + get_bits(column,
        tab->room));
    uint32_t width = mark_width(c);

    c->cells = at;
    c->ticks = (uint32_t *)(void *)(at + mark_align((uint64_t)width
        * tab->rows));
    for (uint32_t i = 0; i < tab->rows; i++) {
        memcpy(c->cells + (size_t)i * width, values + (size_t)i * c->size,
            c->size);
        if (c->toggle)
            c->cells[(size_t)i * width + c->size] = (uint8_t)(bits[i / 64u]
                >> (i % 64u) & 1u);
    }
    return ((uint8_t *)c->ticks + mark_align(4ull * tab->rows));
}

static void lay_marks(const storage_t *r, uint32_t t, row_mark_t *m)
{
    walk_t walk = walk_set(get_set(r, t));
    uint32_t id = walk_next(r, &walk);
    uint8_t *at = (uint8_t *)m + mark_align(sizeof(row_mark_t));
    row_mark_column_t *c;

    m->set = memcpy(at, get_set(r, t), 8u * r->words);
    m->who = memcpy(at + 8u * r->words, get_who(r, &r->tables[t]),
        8u * m->rows);
    m->ticks = (uint32_t *)(void *)((uint8_t *)m->who + 8u * m->rows);
    m->columns = (void *)((uint8_t *)m->ticks + mark_align(4ull * m->rows));
    at = (uint8_t *)(m->columns + m->count);
    c = m->columns;
    for (; id < r->type_room; id = walk_next(r, &walk)) {
        if (!is_kept(r->types[id]))
            continue;
        *c = (row_mark_column_t){ .id = id, .size = r->types[id]->size,
            .toggle = r->types[id]->kept == BRIDGE_TOGGLE };
        at = fill_column(r, t, c, at);
        c++;
    }
}

row_mark_t *storage_mark_table(const storage_t *r, uint32_t t,
    const row_mark_t *old)
{
    uint32_t count = 0;
    uint64_t size = get_mark_size(r, t, &count);
    row_mark_t *m = malloc((size_t)size);

    if (!m)
        return (nullptr);
    *m = (row_mark_t){ .rows = r->tables[t].rows, .count = count };
    lay_marks(r, t, m);
    storage_compare_marks(r, m, old, t);
    return (m);
}
