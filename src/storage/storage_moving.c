/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "bridge_claim.h"
#include "storage_moving.h"
#include "storage_sum.h"

static uint64_t bound_values(const storage_move_t *moves, uint32_t count)
{
    uint64_t len = count * sizeof(uint32_t);

    for (uint32_t k = 0; k < count; k++)
        len += moves[k].from->size;
    return (len);
}

storage_moving_t *storage_open_moves(storage_t *r,
    const storage_move_t *moves, uint32_t count)
{
    uint64_t room = storage_size_plan(r);
    storage_moving_t *v = malloc((size_t)(sizeof(*v) + room
        + bound_values(moves, count)));

    if (!v)
        return (nullptr);
    *v = (storage_moving_t){};
    v->c.r = r;
    v->c.moves = moves;
    v->c.count = count;
    v->plan.room = (uint8_t *)(v + 1);
    v->c.had = (uint32_t *)(void *)(v->plan.room + room);
    v->c.was = (uint8_t *)(v->c.had + count);
    return (v);
}

enum storage_moved storage_try_moves(storage_moving_t *v)
{
    bool fits;

    v->sum = 0;
    BRIDGE_CLAIM(storage_hold_sum(v->c.r, &v->sum));
    fits = storage_fold_moves(v, true);
    BRIDGE_CLAIM(storage_hold_sum(v->c.r, &v->sum));
    return (fits ? STORAGE_MOVED : STORAGE_NO_ROOM);
}

void storage_close_moves(storage_moving_t *v)
{
    free(v);
}
