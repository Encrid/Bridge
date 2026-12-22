/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "storage_cell_marks.h"
#include "storage_marks.h"

static cell_mark_t *make_mark(uint32_t holders, const mark_source_t *s)
{
    uint64_t width = s->size + (uint64_t)s->toggle;
    uint64_t head = mark_align(sizeof(cell_mark_t));
    cell_mark_t *c = malloc((size_t)(head + mark_align(4ull * holders)
        + mark_align(width * holders)));

    if (!c)
        return (nullptr);
    *c = (cell_mark_t){ .holders = holders, .size = s->size,
        .toggle = s->toggle };
    c->ticks = (uint32_t *)(void *)((uint8_t *)c + head);
    c->bytes = (uint8_t *)c->ticks + mark_align(4ull * holders);
    return (c);
}

static void compare_cells(cell_mark_t *now, const cell_mark_t *old,
    const mark_source_t *s, const uint32_t *v)
{
    uint32_t width = cell_width(now);
    const uint8_t *was;
    bool same;

    for (uint32_t i = 0; i < now->holders; i++) {
        was = old && i < old->holders ? old->bytes + (size_t)i * width
            : nullptr;
        same = was && (i < v[1] || mark_is_same(s, i, was));
        if (!same)
            mark_put(s, i, now->bytes + (size_t)i * width);
        else if (now != old)
            memcpy(now->bytes + (size_t)i * width, was, width);
        now->ticks[i] = same ? old->ticks[i] : v[0];
    }
}

static bool refresh_cells(storage_t *r, uint32_t slot, uint32_t tick)
{
    cell_mark_t *old = r->cell_marks[slot];
    cell_mark_t *now;
    mark_source_t s;
    uint32_t v[2] = { tick, 0 };
    bool has = cell_source(r, slot, &s, &v[1]) && v[1];

    if (!has || (old && (old->size != s.size || old->toggle != s.toggle)))
        old = nullptr;
    now = old && old->holders == v[1] ? old : nullptr;
    now = now || !has ? now : make_mark(v[1], &s);
    v[1] = old && !is_since(r->cell_stamps[slot], r->marked) ? old->holders
        : 0;
    if (now && (now != old || v[1] < now->holders)) {
        now->born = old ? old->born : tick;
        compare_cells(now, old, &s, v);
    }
    if (now != r->cell_marks[slot])
        free(r->cell_marks[slot]);
    r->cell_marks[slot] = now;
    return (now || !has);
}

void storage_drop_cell_marks(storage_t *r)
{
    if (!r->cell_marks)
        return;
    for (uint32_t i = 0; i < 2u * r->type_room; i++)
        free(r->cell_marks[i]);
    free(r->cell_marks);
    r->cell_marks = nullptr;
}

bool storage_mark_cells(storage_t *r)
{
    uint32_t tick = r->w->ticks - 1u;
    uint64_t sum = get_type_sum(r);
    bool fresh = !r->cell_marks;

    if (fresh)
        r->cell_marks = calloc(2u * (size_t)r->type_room,
            sizeof(cell_mark_t *));
    if (!r->cell_marks)
        return (false);
    if (fresh || sum != r->type_sum)
        r->typed = tick;
    r->type_sum = sum;
    for (uint32_t slot = 0; slot < 2u * r->type_room; slot++) {
        if (!refresh_cells(r, slot, tick))
            return (false);
    }
    return (true);
}
