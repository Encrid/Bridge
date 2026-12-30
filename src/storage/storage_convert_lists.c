/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_claim.h"
#include "bridge_cut.h"
#include "storage_list.h"

static uint32_t map_offset(const storage_move_t *move, uint32_t at)
{
    const storage_run_t *run = move->runs;

    while (at - run->from >= run->len)
        run++;
    BRIDGE_CLAIM(run < move->runs + move->run_count);
    return (run->to + (at - run->from));
}

void storage_carry_cells(storage_t *r, const storage_move_t *move,
    uint32_t owner)
{
    const storage_type_t *from = move->from;
    const storage_type_t *to = move->to;
    uint32_t j;

    stamp_cells(r, to->id, 1);
    for (uint32_t k = 0; k < from->list_count; k++) {
        j = (uint32_t)(storage_find_list(to, map_offset(move,
            from->lists[k].at)) - to->lists);
        if (!BRIDGE_CUT(convert_cells))
            *get_list_cell(r, to, owner, j) = *get_list_cell(r, from, owner, k);
    }
}
