/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage.h"
#include "storage_age.h"
#include "storage_cell_marks.h"
#include "storage_marks.h"
#include "storage_space_marks.h"

static void age_rows(row_mark_t *m, uint32_t now)
{
    if (!m)
        return;
    age_list(&m->born, 1, now);
    age_list(&m->last, 1, now);
    age_list(m->ticks, m->rows, now);
    for (uint32_t i = 0; i < m->count; i++) {
        age_list(&m->columns[i].last, 1, now);
        age_list(m->columns[i].ticks, m->rows, now);
    }
}

static void age_cells(cell_mark_t *m, uint32_t now)
{
    if (!m)
        return;
    age_list(&m->born, 1, now);
    age_list(m->ticks, m->holders, now);
}

static void age_space(const storage_t *r, uint32_t now)
{
    heap_mark_t *h = r->heap_mark;
    share_mark_t *s = r->share_mark;

    if (h) {
        age_list(&h->born, 1, now);
        age_list(&h->tail, 1, now);
        age_list(h->ticks, h->count, now);
        age_list(h->gaps, h->count, now);
    }
    if (s) {
        age_list(&s->born, 1, now);
        age_list(s->ticks, r->w->arena_space.len / SHARE_CHUNK + 1u, now);
    }
}

void storage_age_marks(storage_t *r)
{
    uint32_t now = r->w->ticks;

    if (BRIDGE_CUT(marks_drop))
        storage_drop_row_marks(r);
    if (BRIDGE_CUT(marks_age))
        return;
    age_list(&r->marked, 1, now);
    age_list(&r->typed, 1, now);
    for (uint32_t t = 0; r->row_marks && t <= r->table_room; t++)
        age_rows(r->row_marks[t], now);
    for (uint32_t i = 0; r->cell_marks && i < 2u * r->type_room; i++)
        age_cells(r->cell_marks[i], now);
    age_space(r, now);
}
