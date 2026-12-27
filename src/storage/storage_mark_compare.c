/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_marks.h"
#include "storage_bytes.h"
#include "storage_reach.h"
#include "storage_row_stamp.h"
#include "storage_view.h"

static bool is_same_shape(const storage_t *r, const row_mark_t *now,
    const row_mark_t *old)
{
    const row_mark_column_t *a;
    const row_mark_column_t *b;

    if (!old || old->count != now->count
        || memcmp(old->set, now->set, 8u * r->words))
        return (false);
    for (uint32_t i = 0; i < now->count; i++) {
        a = &now->columns[i];
        b = &old->columns[i];
        if (a->id != b->id || a->size != b->size || a->toggle != b->toggle)
            return (false);
    }
    return (true);
}

static bool mark_who(mark_pass_t *p, const uint64_t *who)
{
    bool kept;
    bool marked = false;

    for (uint32_t i = 0; i < p->now->rows; i++) {
        kept = p->old && i < p->old->rows && p->old->who[i] == who[i];
        p->now->ticks[i] = kept ? p->old->ticks[i] : p->tick;
        p->now->who[i] = who[i];
        marked |= !kept;
    }
    return (marked);
}

static mark_source_t get_source(const storage_t *r, uint32_t t,
    const row_mark_column_t *c)
{
    uint32_t column = get_columns(r, t)[c->id];

    return ((mark_source_t){ r->w->shared + column,
        (const void *)(r->w->shared + get_bits(column, r->tables[t].room)),
        c->size, c->toggle });
}

static void mark_column(const mark_pass_t *p, row_mark_column_t *now,
    const row_mark_column_t *old)
{
    uint32_t width = mark_width(now);
    uint8_t *cell;
    bool same;
    bool marked = false;

    for (uint32_t i = 0; i < p->now->rows; i++) {
        cell = now->cells + (size_t)i * width;
        same = p->now->ticks[i] != p->tick && (!p->stamped
            || (mark_is_same(&p->src, i, old->cells + (size_t)i * width)
            && !BRIDGE_CUT(marks_stamped)));
        if (!same)
            mark_put(&p->src, i, cell);
        else if (now != old)
            memcpy(cell, old->cells + (size_t)i * width, width);
        now->ticks[i] = same ? old->ticks[i] : p->tick;
        marked |= !same;
    }
    now->last = marked ? p->tick : old->last;
}

void storage_compare_marks(const storage_t *r, row_mark_t *now,
    const row_mark_t *old, uint32_t t)
{
    mark_pass_t p = { now, is_same_shape(r, now, old) ? old : nullptr,
        r->w->ticks - 1u, false, {} };
    bool moved = false;
    row_mark_column_t *c;

    now->born = p.old ? p.old->born : p.tick;
    if (p.old != now || is_since(*get_row_stamp(r, t), r->marked))
        moved = mark_who(&p, get_who(r, &r->tables[t]));
    for (uint32_t i = 0; i < now->count; i++) {
        c = &now->columns[i];
        p.stamped = is_since(*get_stamp(r, t, c->id), r->marked);
        if (p.old == now && !p.stamped && !moved)
            continue;
        p.src = get_source(r, t, c);
        mark_column(&p, c, p.old ? &p.old->columns[i] : nullptr);
    }
}
