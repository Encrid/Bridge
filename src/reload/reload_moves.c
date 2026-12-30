/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "abi.h"
#include "bridge_cut.h"
#include "reload.h"

static void set_move(const declared_type_t *c, storage_move_t *move,
    storage_run_t *whole)
{
    const declared_type_t *was = c->replaces;
    uint32_t size = c->size < was->size ? c->size : was->size;

    *whole = (storage_run_t){ 0, 0, size };
    *move = (storage_move_t){ abi_rows_of(c), c->type, whole, 1 };
    if (!was->runs)
        return;
    move->runs = was->runs;
    move->run_count = was->run_count;
}

bool reload_moves_here(const reloading_t *reloads, uint32_t i, uint32_t j)
{
    const declared_type_t *c = reloads[i].n->declared[j];
    uint32_t k = 0;

    while (k < i && !abi_declares(reloads[k].n, c))
        k++;
    return (c->replaces && (k == i || BRIDGE_CUT(group_moves_twice)));
}

static uint32_t add_moves(const reloading_t *reloads, uint32_t i,
    storage_move_t *moves, storage_run_t *whole)
{
    const module_t *n = reloads[i].n;
    uint32_t k = 0;

    for (uint32_t j = 0; j < n->declared_count; j++) {
        if (moves && reload_moves_here(reloads, i, j))
            set_move(n->declared[j], &moves[k], &whole[k]);
        k += reload_moves_here(reloads, i, j);
    }
    return (k);
}

int reload_refuse_move(reloading_t *r, enum storage_moved moved,
    uint32_t count)
{
    const bridge_world_t *w = r->w;

    if (moved == STORAGE_MOVED)
        return (0);
    if (moved == STORAGE_NO_MEMORY)
        return (module_fail(&r->err, "out of memory: there was none to "
            "carry across the values of what it keeps another way, %u of "
            "its components", count));
    return (module_fail(&r->err, "what it keeps another way, %u of its "
        "components, could not be moved: [budget] tables of %u, [budget] "
        "columns of %u bytes or [budget] references of %u has no room for "
        "the rows where they are to go, while they are still where they were",
        count, w->tables, w->columns_len, w->references));
}

int reload_open_rows(reloading_t *reloads, uint32_t count, reload_rows_t *v)
{
    uint32_t k = 0;

    for (uint32_t i = 0; i < count; i++)
        v->total += add_moves(reloads, i, nullptr, nullptr);
    if (!v->total)
        return (0);
    v->moves = calloc(v->total, sizeof(*v->moves));
    v->whole = calloc(v->total, sizeof(*v->whole));
    for (uint32_t i = 0; v->moves && v->whole && i < count; i++)
        k += add_moves(reloads, i, &v->moves[k], &v->whole[k]);
    if (v->moves && v->whole)
        v->moving = storage_open_moves(reloads->w->storage, v->moves,
            v->total);
    return (reload_refuse_move(reloads, v->moving ? STORAGE_MOVED
        : STORAGE_NO_MEMORY, v->total));
}
