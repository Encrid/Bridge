/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_sum.h"

#ifdef BRIDGE_TEST_BUILD

static uint64_t add(uint64_t sum, const void *at, size_t len)
{
    const uint8_t *bytes = at;
    uint64_t word;
    size_t i = 0;

    for (; bytes && i + 8 <= len; i += 8) {
        memcpy(&word, bytes + i, 8);
        sum = (sum ^ word) * 0x9e3779b97f4a7c15u;
        sum ^= sum >> 29;
    }
    for (; bytes && i < len; i++)
        sum = (sum ^ bytes[i]) * 0x100000001b3u;
    return (sum);
}

static uint64_t add_tables(uint64_t sum, const storage_t *r)
{
    const size_t n = (size_t)r->table_room + 1;
    const size_t cells = 4 * n * r->type_room;

    sum = add(sum, r->tables, n * sizeof(*r->tables));
    sum = add(sum, r->table_next, 4 * n);
    sum = add(sum, r->sets, 8 * n * r->words);
    sum = add(sum, r->hash, 4 * (size_t)r->hash_room);
    sum = add(sum, r->set_table, 4 * (size_t)r->set_room);
    sum = add(sum, r->dirty, 4 * (size_t)r->dirty_count);
    sum = add(sum, r->columns, cells);
    sum = add(sum, r->stamps, cells);
    sum = add(sum, r->row_stamps, 4 * n);
    sum = add(sum, r->cell_stamps, 8 * (size_t)r->type_room);
    return (add(sum, r->item_stamps, 4 * (size_t)r->type_room));
}

static uint64_t add_entities(uint64_t sum, const storage_t *r)
{
    const size_t n = r->w->entities;
    const size_t bits = 8 * (size_t)r->bit_words;

    sum = add(sum, r->index, n * sizeof(*r->index));
    sum = add(sum, r->folded, n);
    sum = add(sum, r->page_stamps, 4 * (n / STAMP_PAGE + 1));
    sum = add(sum, r->where, 4 * n * r->set_room);
    sum = add(sum, r->given, bits * r->direct_room);
    sum = add(sum, r->husks, bits);
    sum = add(sum, r->doom_bits, bits);
    sum = add(sum, r->left_bits, bits);
    sum = add(sum, r->by_target, 4 * n);
    sum = add(sum, r->by_holder, 4 * n);
    return (add(sum, r->refs, r->ref_high * sizeof(*r->refs)));
}

static uint64_t sum_storage(const storage_t *r)
{
    const bridge_world_t *w = r->w;
    const region_t *space = &w->column_space;
    const storage_terms_t *s;
    uint64_t sum = add(1, r, sizeof(*r));

    sum = add(sum, space, sizeof(*space));
    sum = add(sum, space->gaps, space->count * sizeof(*space->gaps));
    sum = add(sum, &w->layout_moved, sizeof(w->layout_moved));
    sum = add(sum, w->shared, w->shared_len);
    sum = add(sum, r->who, w->columns_len);
    for (uint32_t i = 0; i < r->system_count; i++) {
        s = r->systems[i];
        sum = add(sum, s, sizeof(*s));
        sum = add(sum, s->list, 4 * (size_t)s->matched);
        sum = add(sum, s->pos, 4 * ((size_t)r->table_room + 1));
    }
    return (add_entities(add_tables(sum, r), r));
}

bool storage_hold_sum(const storage_t *r, uint64_t *sum)
{
    const uint64_t was = *sum;

    *sum = sum_storage(r);
    return (!was || was == *sum);
}

#endif
