/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_delta.h"

void storage_merge_column(delta_merge_t *m, image_in_t *in, image_out_t *o)
{
    uint32_t id = image_u32(in);
    uint64_t len;

    image_pad(in, 4);
    len = storage_column_len(m->r, id, m->rows);
    if (!image_check(in, len != UINT64_MAX, "a column of the delta names no "
        "type"))
        return;
    image_put_u32(o, id);
    image_put_u32(o, 0);
    delta_copy(in, o, len);
}

static void copy_whole(delta_merge_t *m, uint32_t n)
{
    image_put_u32(m->o, n);
    image_put_u32(m->o, 0);
    delta_copy(m->d, m->o, 8ull * m->rows);
    for (uint32_t i = 0; i < n && !m->d->why; i++)
        storage_merge_column(m, m->d, m->o);
}

static void count_bytes(delta_merge_t *m, uint64_t from)
{
    uint64_t heads = m->r->table_room * (16u + 8ull * m->r->type_room);
    uint64_t most = heads + m->r->w->columns_len;

    if (BRIDGE_CUT(storage_merge_sets))
        most = heads + 8ull * m->top;
    m->held += m->o->len - from;
    (void)image_check(m->d, (m->held <= most) | BRIDGE_CUT(storage_merge_most),
        "the tables of the delta are more than [budget] columns");
}

static void merge_entry(delta_merge_t *m)
{
    uint64_t from = m->o->len;
    uint32_t v[4];

    for (uint32_t i = 0; i < 4; i++)
        v[i] = image_u32(m->d);
    if (!image_check(m->d, v[0] > m->high, "a table of the delta is out of "
        "its order") || !image_check(m->d, v[3] <= 1u, "a table of the "
        "delta is neither whole nor a part") || !image_check(m->d, v[1]
        <= m->top, "the tables of the delta hold more rows than its index"))
        return;
    m->high = v[0];
    m->rows = v[1];
    image_put_u32(m->o, v[0]);
    image_put_u32(m->o, v[1]);
    if (v[3])
        storage_merge_part(m, v[0], v[2]);
    else
        copy_whole(m, v[2]);
    count_bytes(m, from);
}

void storage_merge_rows(delta_merge_t *m)
{
    uint32_t count = image_u32(m->d);

    image_pad(m->d, 4);
    m->left = image_u32(m->b);
    image_pad(m->b, 4);
    m->high = 0;
    m->held = 0;
    image_put_u32(m->o, count);
    image_put_u32(m->o, 0);
    for (uint32_t i = 0; i < count && !m->d->why; i++)
        merge_entry(m);
}
