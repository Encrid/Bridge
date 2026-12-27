/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "bridge_cut.h"
#include "bridge_inside.h"
#include "reload.h"

static bool moves_here(const reloading_t *reloads, uint32_t i, uint32_t j)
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
        if (moves && moves_here(reloads, i, j))
            reload_set_move(n->declared[j], &moves[k], &whole[k]);
        k += moves_here(reloads, i, j);
    }
    return (k);
}

static enum storage_moved do_moves(reloading_t *reloads, uint32_t count,
    uint32_t total)
{
    storage_move_t *moves = calloc(total, sizeof(*moves));
    storage_run_t *whole = calloc(total, sizeof(*whole));
    enum storage_moved moved = STORAGE_NO_MEMORY;
    uint32_t k = 0;

    for (uint32_t i = 0; moves && whole && i < count; i++)
        k += add_moves(reloads, i, &moves[k], &whole[k]);
    if (moves && whole)
        moved = storage_convert(reloads[0].w->storage, moves, total);
    free(moves);
    free(whole);
    return (moved);
}

int reload_move_group(reloading_t *reloads, uint32_t count, char *why,
    size_t len)
{
    enum storage_moved moved;
    uint32_t total = 0;

    for (uint32_t i = 0; i < count; i++)
        total += add_moves(reloads, i, nullptr, nullptr);
    if (reload_check_left(reloads, count, &reloads[0].err)) {
        snprintf(why, len, "%s", reloads[0].err.text);
        return (1);
    }
    moved = total ? do_moves(reloads, count, total) : STORAGE_MOVED;
    if (moved != STORAGE_MOVED) {
        reload_refuse_move(&reloads[0], moved, total);
        snprintf(why, len, "%s", reloads[0].err.text);
        return (1);
    }
    for (uint32_t i = 0; i < count; i++)
        reload_settle(reloads[i].w, reloads[i].n);
    return (0);
}

void reload_commit_group(bridge_world_t *w, reloading_t *reloads,
    uint32_t count)
{
    uint32_t i = 0;

    while (i < count) {
        reload_swap(&reloads[i]);
        bridge_resume(w, reloads[i].n);
        i++;
    }
}
