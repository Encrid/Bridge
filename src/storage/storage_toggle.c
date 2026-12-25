/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage.h"
#include "storage_bytes.h"
#include "storage_reach.h"
#include "storage_sets.h"
#include "storage_stamp.h"
#include "storage_tell.h"
#include "storage_walk.h"
#include "storage_written.h"

constexpr uint32_t COUNT_AT = 12;

static uint64_t read_word(const storage_t *r, uint32_t bits, uint32_t i,
    uint32_t rows)
{
    uint64_t word;

    memcpy(&word, r->w->shared + bits + 8u * i, 8);
    if ((i + 1) * 64 > rows)
        word &= (1ull << (rows % 64)) - 1;
    return (word);
}

static void count_on(const storage_t *r, uint32_t t, uint32_t id)
{
    const table_t *tab = &r->tables[t];
    uint32_t column = get_columns(r, t)[id];
    uint32_t words = (uint32_t)bits_words(tab->rows);
    uint32_t bits;
    uint32_t on = 0;

    if (!column)
        return;
    bits = get_bits(column, tab->room);
    for (uint32_t i = 0; i < words; i++)
        on += (uint32_t)__builtin_popcountll(read_word(r, bits, i, tab->rows));
    memcpy(r->w->shared + column - COUNT_AT, &on, 4);
}

void storage_count_table(storage_t *r, uint32_t t)
{
    walk_t walk = walk_set(get_set(r, t));
    uint32_t id = walk_next(r, &walk);

    while (id < r->type_room) {
        if (r->types[id]->kept == BRIDGE_TOGGLE)
            count_on(r, t, id);
        id = walk_next(r, &walk);
    }
}

void storage_count_written(storage_t *r, const bridge_system_t *s)
{
    const storage_terms_t *m = s->matched;
    const storage_type_t *type;
    written_t walk;

    for (uint32_t k = 0; m && k < s->terms; k++) {
        if (!s->term[k].writes)
            continue;
        type = s->term[k].touches->type;
        if (type->kept != BRIDGE_TOGGLE)
            continue;
        walk = walk_written(r, s, k);
        for (uint32_t t = next_written(r, &walk); t;
            t = next_written(r, &walk))
            count_on(r, t, type->id);
    }
}

bool storage_set_toggle(storage_t *r, uint64_t id, const storage_type_t *type,
    bool on)
{
    uint32_t index = (uint32_t)id;
    uint32_t t = is_alive(r, id) ? r->index[index].table : 0;
    uint32_t column = t ? get_columns(r, t)[type->id] : 0;
    uint32_t row;
    uint8_t *byte;

    if (!column)
        return (false);
    row = r->index[index].row;
    byte = r->w->shared + get_bits(column, r->tables[t].room) + row / 8;
    if (on)
        *byte |= (uint8_t)(1u << (row % 8));
    else
        *byte &= (uint8_t)~(1u << (row % 8));
    count_on(r, t, type->id);
    stamp_column(r, t, type->id, r->w->ticks);
    storage_tick(r);
    return (true);
}
