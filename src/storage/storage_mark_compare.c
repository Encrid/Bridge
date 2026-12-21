/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_marks.h"
#include "storage_stamp.h"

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

static bool mark_who(mark_pass_t *p)
{
    bool kept;
    bool marked = false;

    for (uint32_t i = 0; i < p->now->rows; i++) {
        kept = p->old && i < p->old->rows
            && p->old->who[i] == p->now->who[i];
        p->now->ticks[i] = kept ? p->old->ticks[i] : p->tick;
        marked |= !kept;
    }
    return (marked);
}

static bool mark_column(const mark_pass_t *p, row_mark_column_t *now,
    const row_mark_column_t *old)
{
    uint32_t width = mark_width(now);
    uint8_t *cell;
    bool same;
    bool marked = false;

    for (uint32_t i = 0; i < p->now->rows; i++) {
        cell = now->cells + (size_t)i * width;
        same = old && i < p->old->rows
            && !memcmp(old->cells + (size_t)i * width, cell, width);
        if (!same && old && !p->stamped && i < p->old->rows
            && p->old->who[i] == p->now->who[i]) {
            memcpy(cell, old->cells + (size_t)i * width, width);
            same = true;
        }
        now->ticks[i] = same ? old->ticks[i] : p->tick;
        marked |= !same;
    }
    return (marked);
}

void storage_compare_marks(const storage_t *r, row_mark_t *now,
    const row_mark_t *old, uint32_t t)
{
    mark_pass_t p = { now, is_same_shape(r, now, old) ? old : nullptr,
        r->w->ticks - 1u, false };
    const row_mark_column_t *before;
    row_mark_column_t *c;

    now->born = p.old ? p.old->born : p.tick;
    now->last = mark_who(&p) || !p.old ? p.tick : p.old->last;
    for (uint32_t i = 0; i < now->count; i++) {
        c = &now->columns[i];
        before = p.old ? &p.old->columns[i] : nullptr;
        p.stamped = is_since(*get_stamp(r, t, c->id), r->marked);
        c->last = mark_column(&p, c, before) || !before ? p.tick
            : before->last;
    }
}
