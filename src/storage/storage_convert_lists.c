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
    uint32_t index)
{
    const storage_type_t *from = move->from;
    const storage_type_t *to = move->to;
    uint32_t owner = carrier_of(to, index);
    uint32_t was = BRIDGE_CUT(convert_lone) ? owner : carrier_of(from, index);
    uint32_t j;

    stamp_cells(r, to->id, 1);
    for (uint32_t k = 0; k < to->list_count; k++)
        *get_list_cell(r, to, owner, k) = BRIDGE_CUT(convert_rooms)
            ? (bridge_list_cell_t){} : cell_of(&to->lists[k], 0, 0);
    for (uint32_t k = 0; k < from->list_count; k++) {
        j = (uint32_t)(storage_find_list(to, map_offset(move,
            from->lists[k].at)) - to->lists);
        if (!BRIDGE_CUT(convert_cells))
            *get_list_cell(r, to, owner, j) = *get_list_cell(r, from, was, k);
    }
}

void storage_carry_blocks(storage_t *r, const storage_move_t *move)
{
    const storage_type_t *to = move->to;
    heap_block_t *b = r->w->heap.blocks;
    const heap_block_t *end = b + r->w->heap.count;

    for (; b < end; b++) {
        if (b->type != move->from->id)
            continue;
        b->type = to->id;
        if (!BRIDGE_CUT(rekey_owner))
            b->owner = id_of(r, carrier_of(to, (uint32_t)b->owner));
    }
    r->w->heap.edits++;
}
