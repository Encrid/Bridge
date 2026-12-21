/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "storage.h"
#include "storage_marks.h"
#include "storage_sets.h"
#include "storage_stamp.h"
#include "storage_walk.h"

static bool has_moved(const storage_t *r, uint32_t t)
{
    walk_t walk = walk_set(get_set(r, t));
    uint32_t id = walk_next(r, &walk);

    if (is_since(r->row_stamps[t], r->marked))
        return (true);
    while (id < r->type_room) {
        if (is_since(*get_stamp(r, t, id), r->marked))
            return (true);
        id = walk_next(r, &walk);
    }
    return (false);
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
    if (old && !has_moved(r, t))
        return (true);
    now = storage_mark_table(r, t, old);
    if (!now)
        return (false);
    free(old);
    r->row_marks[t] = now;
    return (true);
}

void storage_drop_row_marks(storage_t *r)
{
    if (!r->row_marks)
        return;
    for (uint32_t t = 0; t <= r->table_room; t++)
        free(r->row_marks[t]);
    free(r->row_marks);
    r->row_marks = nullptr;
}

bool storage_mark_rows(storage_t *r)
{
    if (!r->stamps || (r->row_marks && r->marked == r->w->ticks))
        return (true);
    if (!r->row_marks)
        r->row_marks = calloc((size_t)r->table_room + 1, sizeof(row_mark_t *));
    if (!r->row_marks)
        return (false);
    for (uint32_t t = 1; t <= r->table_room; t++) {
        if (!refresh_table(r, t)) {
            storage_drop_row_marks(r);
            return (false);
        }
    }
    r->marked = r->w->ticks;
    return (true);
}
