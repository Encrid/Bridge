/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_delta.h"

static void skip_entry(delta_merge_t *m)
{
    image_out_t sink = {};
    uint32_t rows = m->rows;
    uint32_t n;

    (void)image_u32(m->b);
    m->rows = image_u32(m->b);
    n = image_u32(m->b);
    image_pad(m->b, 4);
    delta_copy(m->b, &sink, 8ull * m->rows);
    for (uint32_t i = 0; i < n; i++)
        storage_merge_column(m, m->b, &sink);
    m->rows = rows;
    m->left--;
}

static bool is_base_fit(delta_merge_t *m, uint32_t t)
{
    const uint8_t *at = m->left ? delta_at(m->b, m->b->pos, 4) : nullptr;
    uint32_t v = 0;

    if (at)
        memcpy(&v, at, 4);
    return (image_check(m->d, at && v == t, "a part of the delta differs "
        "from the table of its image") && image_check(m->d, m->rows
        <= m->r->w->entities, "a part of the delta holds more rows than the "
        "world holds entities"));
}

static uint32_t take_runs(delta_merge_t *m, uint32_t id, uint32_t *n)
{
    const uint8_t *at = *n ? delta_at(m->d, m->d->pos, 4) : nullptr;

    if (!at || memcmp(at, &id, 4))
        return (0);
    (void)image_u32(m->d);
    n[0]--;
    return (image_u32(m->d));
}

static void merge_columns(delta_merge_t *m, uint32_t n, uint32_t count)
{
    const storage_type_t *type;
    const uint8_t *base;
    uint32_t id;
    uint64_t bits;

    for (uint32_t i = 0; i < count && !m->d->why; i++) {
        id = image_u32(m->b);
        image_pad(m->b, 4);
        type = m->r->types[id];
        bits = type->kept == BRIDGE_TOGGLE ? 8ull * ((m->was + 63u) / 64u) : 0;
        base = image_take(m->b, storage_column_len(m->r, id, m->was));
        m->runs = take_runs(m, id, &n);
        image_put_u32(m->o, id);
        image_put_u32(m->o, 0);
        if (bits)
            storage_merge_bits(m, base, type->size);
        storage_merge_bytes(m, base + bits, type->size, bits);
    }
    (void)image_check(m->d, !n, "a column of the delta is not a column of "
        "its table");
}

void storage_merge_part(delta_merge_t *m, uint32_t t, uint32_t n)
{
    uint32_t count;
    const uint8_t *who;

    while (m->left && delta_peek(m->b) < t)
        skip_entry(m);
    if (!is_base_fit(m, t))
        return;
    (void)image_u32(m->b);
    m->was = image_u32(m->b);
    count = image_u32(m->b);
    image_pad(m->b, 4);
    image_put_u32(m->o, count);
    image_put_u32(m->o, 0);
    who = image_take(m->b, 8ull * m->was);
    m->runs = image_u32(m->d);
    image_pad(m->d, 4);
    storage_merge_bytes(m, who, 8, false);
    merge_columns(m, n, count);
    m->left--;
}
