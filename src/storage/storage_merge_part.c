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
    const uint8_t *at = m->left ? delta_at(m->b, m->b->pos, 8) : nullptr;
    uint32_t v[2] = {};

    if (at)
        memcpy(v, at, 8);
    return (image_check(m->d, at && v[0] == t && v[1] == m->rows, "a part "
        "of the delta differs from the table of its image"));
}

static void merge_columns(delta_merge_t *m, uint32_t n, uint32_t count)
{
    image_out_t sink = {};
    const uint8_t *id;

    for (uint32_t i = 0; i < count && !m->d->why; i++) {
        id = n ? delta_at(m->d, m->d->pos, 4) : nullptr;
        if (id && !memcmp(id, m->b->at + m->b->pos, 4)) {
            storage_merge_column(m, m->d, m->o);
            storage_merge_column(m, m->b, &sink);
            n--;
        } else
            storage_merge_column(m, m->b, m->o);
    }
    (void)image_check(m->d, !n, "a column of the delta is not a column of "
        "its table");
}

void storage_merge_part(delta_merge_t *m, uint32_t t, uint32_t n)
{
    uint32_t count;

    while (m->left && delta_peek(m->b) < t)
        skip_entry(m);
    if (!is_base_fit(m, t))
        return;
    (void)image_u64(m->b);
    count = image_u32(m->b);
    image_pad(m->b, 4);
    image_put_u32(m->o, count);
    image_put_u32(m->o, 0);
    delta_copy(m->b, m->o, 8ull * m->rows);
    merge_columns(m, n, count);
    m->left--;
}
