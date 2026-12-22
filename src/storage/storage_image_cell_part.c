/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_image.h"
#include "storage_cell_marks.h"
#include "storage_marks.h"

static void put_run(const cell_mark_t *c, const uint32_t *at, image_out_t *o)
{
    uint32_t width = cell_width(c);
    uint32_t count = at[1] - at[0];
    uint64_t len = (uint64_t)c->size * count;

    image_put_u32(o, at[0]);
    image_put_u32(o, count);
    for (uint32_t i = at[0]; c->toggle && i < at[1]; i++)
        image_put(o, c->bytes + (size_t)i * width + c->size, 1);
    if (c->toggle)
        image_put_zero(o, mark_align(count) - count);
    for (uint32_t i = at[0]; i < at[1]; i++)
        image_put(o, c->bytes + (size_t)i * width, c->size);
    image_put_zero(o, mark_align(len) - len);
}

bool storage_image_parted(const storage_t *r, const image_out_t *o)
{
    return (o->delta && r->cell_marks && !is_since(r->typed, o->since));
}

bool storage_image_cell_part(const storage_t *r, uint32_t slot,
    uint32_t holders, image_out_t *o)
{
    const cell_mark_t *c = get_cell_mark(r, slot);
    bool part = c && c->holders == holders && !is_since(c->born, o->since);
    uint32_t at[2] = {};

    if (!storage_image_parted(r, o))
        return (false);
    image_put_u32(o, part);
    image_put_u32(o, part ? count_runs(c->ticks, c->holders, o->since) : 0);
    while (part && get_run(c->ticks, c->holders, o->since, at)) {
        put_run(c, at, o);
        at[0] = at[1];
    }
    return (part);
}
