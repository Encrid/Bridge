/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bridge_cut.h"
#include "storage.h"
#include "storage_cell_marks.h"
#include "storage_marks.h"
#include "storage_sets.h"
#include "storage_space_marks.h"
#include "storage_row_stamp.h"
#include "storage_walk.h"

static bool has_moved(const storage_t *r, uint32_t t, const row_mark_t *old)
{
    walk_t walk = walk_set(get_set(r, t));
    uint32_t id = walk_next(r, &walk);

    if ((old->rows != r->tables[t].rows) & !BRIDGE_CUT(storage_marks_rows))
        return (true);
    if (is_since(*get_row_stamp(r, t), r->marked))
        return (true);
    while (id < r->type_room) {
        if (is_since(*get_stamp(r, t, id), r->marked))
            return (true);
        id = walk_next(r, &walk);
    }
    return (false);
}

static bool is_alike(const storage_t *r, uint32_t t, const row_mark_t *old)
{
    walk_t walk = walk_set(get_set(r, t));
    const row_mark_column_t *c = old->columns;
    const storage_type_t *type;

    if (old->rows != r->tables[t].rows
        || memcmp(old->set, get_set(r, t), 8u * r->words))
        return (false);
    for (uint32_t id = walk_next(r, &walk); id < r->type_room;
        id = walk_next(r, &walk)) {
        type = r->types[id];
        if (!mark_is_kept(type))
            continue;
        if (c == old->columns + old->count || c->id != id
            || ((c->size != type->size) & !BRIDGE_CUT(storage_marks_shape))
            || ((c->toggle != (type->kept == BRIDGE_TOGGLE))
            & !BRIDGE_CUT(storage_marks_shape)))
            return (false);
        c++;
    }
    return (c == old->columns + old->count);
}

static bool refresh_table(storage_t *r, uint32_t t)
{
    row_mark_t *old = r->row_marks[t];
    row_mark_t *now;

    if (!r->tables[t].live || !r->tables[t].rows) {
        free(old);
        r->row_marks[t] = nullptr;
        return (true);
    }
    if (old && !has_moved(r, t, old))
        return (true);
    if (old && is_alike(r, t, old)) {
        storage_compare_marks(r, old, old, t);
        return (true);
    }
    now = storage_mark_table(r, t, old);
    if (!now)
        return (false);
    free(old);
    r->row_marks[t] = now;
    return (true);
}

void storage_drop_row_marks(storage_t *r)
{
    storage_drop_cell_marks(r);
    storage_drop_space_marks(r);
    if (!r->row_marks)
        return;
    for (uint32_t t = 0; t <= r->table_room; t++)
        free(r->row_marks[t]);
    free(r->row_marks);
    r->row_marks = nullptr;
}

bool storage_mark_rows(storage_t *r)
{
    bool done = true;

    if (!r->stamps)
        return (true);
    if (!r->row_marks)
        r->row_marks = calloc((size_t)r->table_room + 1, sizeof(row_mark_t *));
    if (!r->row_marks)
        return (false);
    for (uint32_t t = 1; t <= r->table_room && done; t++)
        done = refresh_table(r, t);
    done = done && storage_mark_cells(r)
        && storage_mark_heap(r, r->w->ticks - 1u)
        && storage_mark_shares(r, r->w->ticks - 1u);
    if (!done) {
        storage_drop_row_marks(r);
        return (false);
    }
    r->marked = r->w->ticks;
    return (true);
}
