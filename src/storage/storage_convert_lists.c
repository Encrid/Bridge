/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_list.h"

static uint32_t map_offset(const storage_move_t *move, uint32_t at)
{
    const storage_run_t *run;

    for (uint32_t i = 0; i < move->run_count; i++) {
        run = &move->runs[i];
        if (at >= run->from && at - run->from < run->len)
            return (run->to + (at - run->from));
    }
    return (UINT32_MAX);
}

static uint32_t find_list_at(const storage_type_t *type, uint32_t at)
{
    uint32_t k = 0;

    while (k < type->list_count && type->lists[k].at != at)
        k++;
    return (k);
}

void storage_carry_cells(storage_t *r, const storage_move_t *move,
    uint32_t owner)
{
    const storage_type_t *from = move->from;
    const storage_type_t *to = move->to;
    uint32_t j;

    for (uint32_t k = 0; k < from->list_count; k++) {
        j = find_list_at(to, map_offset(move, from->lists[k].at));
        if (j < to->list_count)
            *get_list_cell(r, to, owner, j) = *get_list_cell(r, from, owner,
                k);
    }
}
