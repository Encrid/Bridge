/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"
#include "storage_bytes.h"
#include "storage_marks.h"
#include "storage_reach.h"
#include "storage_view.h"

static void put_cells(const storage_t *r, uint32_t t,
    const row_mark_column_t *c, image_out_t *o)
{
    uint32_t column = get_columns(r, t)[c->id];
    const uint64_t *bits = (const void *)(r->w->shared + get_bits(column,
        r->tables[t].room));
    const uint32_t *run = o->run;
    uint64_t n = run[1] - run[0];
    uint8_t bit;

    for (uint32_t i = run[0]; c->toggle && i < run[1]; i++) {
        bit = (uint8_t)(bits[i / 64u] >> (i % 64u) & 1u);
        image_put(o, &bit, 1);
    }
    if (c->toggle)
        image_put_zero(o, mark_align(n) - n);
    image_put(o, r->w->shared + column + (uint64_t)c->size * run[0],
        c->size * n);
    image_put_zero(o, mark_align(c->size * n) - c->size * n);
}

static void put_column_runs(const storage_t *r, uint32_t t,
    const row_mark_column_t *c, image_out_t *o)
{
    uint32_t rows = r->tables[t].rows;

    o->run[0] = 0;
    image_put_u32(o, c->id);
    image_put_u32(o, count_runs(c->ticks, rows, o->since));
    while (get_run(c->ticks, rows, o->since, o->run)) {
        image_put_u32(o, o->run[0]);
        image_put_u32(o, o->run[1] - o->run[0]);
        put_cells(r, t, c, o);
        o->run[0] = o->run[1];
    }
}

static void put_who_runs(const storage_t *r, uint32_t t,
    const row_mark_t *mark, image_out_t *o)
{
    const uint64_t *who = get_who(r, &r->tables[t]);
    uint32_t at[2] = {};

    image_put_u32(o, count_runs(mark->ticks, mark->rows, o->since));
    image_put_u32(o, 0);
    while (get_run(mark->ticks, mark->rows, o->since, at)) {
        image_put_u32(o, at[0]);
        image_put_u32(o, at[1] - at[0]);
        image_put(o, who + at[0], 8ull * (at[1] - at[0]));
        at[0] = at[1];
    }
}

static uint32_t count_changed(const row_mark_t *mark, uint32_t since)
{
    uint32_t count = 0;

    for (uint32_t i = 0; i < mark->count; i++)
        count += is_since(mark->columns[i].last, since);
    return (count);
}

void storage_image_part(const storage_t *r, uint32_t t, image_out_t *o)
{
    const row_mark_t *mark = r->row_marks[t];

    image_put_u32(o, t);
    image_put_u32(o, mark->rows);
    image_put_u32(o, count_changed(mark, o->since));
    image_put_u32(o, 1);
    put_who_runs(r, t, mark, o);
    for (uint32_t i = 0; i < mark->count; i++)
        if (is_since(mark->columns[i].last, o->since))
            put_column_runs(r, t, &mark->columns[i], o);
}
