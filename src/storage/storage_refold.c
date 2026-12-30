/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_fold.h"
#include "storage_moving.h"

static void fold_in(storage_t *r, uint32_t index)
{
    if (r->folded[index] & TOUCHED)
        return;
    r->folded[index] = TOUCHED;
    r->changed[r->changed_count] = index;
    r->changed_count++;
    get_carried(r, index, get_work(r, index));
}

static void retype(storage_t *r, uint32_t index, void *ctx)
{
    const storage_move_t *move = ctx;
    uint32_t to = carrier_of(move->to, index);

    fold_in(r, index);
    set_take(get_work(r, index), move->from->id);
    set_put(get_work(r, to), move->to->id);
}

static void fold_singles(const convert_t *c)
{
    const storage_move_t *move;
    uint32_t k = 0;

    while (k < c->count) {
        move = &c->moves[k];
        if (move->to->kept == BRIDGE_SINGLETON
            && storage_count_carriers(c->r, move->from))
            fold_in(c->r, 0);
        k++;
    }
}

void storage_fold_carriers(const convert_t *c)
{
    fold_singles(c);
    for (uint32_t k = 0; k < c->count; k++)
        storage_visit_carriers(c->r, c->moves[k].from, retype,
            (void *)(uintptr_t)&c->moves[k]);
}
