/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"
#include "storage_saved.h"

static bool is_empty(const storage_saved_t *s, uint32_t t)
{
    return (s->tables[t].live && !s->tables[t].rows);
}

static uint8_t *copy_row(uint8_t *at, void *row, size_t len, bool back)
{
    if (back)
        memcpy(row, at, len);
    else
        memcpy(at, row, len);
    return (at + len);
}

static void copy_marks(const storage_t *r, const storage_saved_t *s, bool back)
{
    size_t room = r->type_room;
    uint8_t *at = s->marks;
    bool rows = back & !BRIDGE_CUT(put_rows);

    if (at && r->stamps) {
        at = copy_row(at, r->row_stamps, (size_t)4 * (r->table_room + 1u),
            rows);
        at = copy_row(at, r->stamps, 4u * room, rows);
    }
    for (uint32_t t = 1; at && t < s->was.table_high; t++) {
        if (is_empty(s, t) && r->col_hash)
            at = copy_row(at, r->col_hash + t * room, 8u * room, back);
        if (is_empty(s, t) && r->stamps)
            at = copy_row(at, r->stamps + t * room, 4u * room, back);
    }
}

bool storage_save_marks(const storage_t *r, storage_saved_t *s)
{
    size_t n = 1;

    for (uint32_t t = 1; t < s->was.table_high; t++)
        n += is_empty(s, t);
    s->marks = malloc(n * 12u * r->type_room
        + (size_t)4 * (r->table_room + 1u));
    copy_marks(r, s, false);
    return (s->marks != nullptr);
}

void storage_put_marks(const storage_t *r, const storage_saved_t *s)
{
    copy_marks(r, s, !BRIDGE_CUT(put_marks));
}
