/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_apply.h"
#include "storage_convert.h"
#include "storage_forget.h"
#include "storage_saved.h"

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
    uint32_t to = move->to->kept == BRIDGE_SINGLETON ? 0 : index;

    fold_in(r, index);
    set_take(get_work(r, index), move->from->id);
    fold_in(r, to);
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

static enum storage_moved find_room(storage_t *r, storage_saved_t *s)
{
    uint32_t i = 0;

    if (!storage_save_tables(r, s) || !storage_save_marks(r, s))
        return (STORAGE_NO_MEMORY);
    while (i < r->changed_count) {
        reserve_one(r, r->changed[i]);
        i++;
    }
    if (!storage_save_blocks(r, s))
        return (STORAGE_NO_MEMORY);
    for (i = 0; i < r->changed_count; i++)
        room_one(r, r->changed[i]);
    storage_room_refs(r, !BRIDGE_CUT(move_refs_first));
    i = 0;
    while (i < r->changed_count && !(r->folded[r->changed[i]] & DROPPED))
        i++;
    return (i < r->changed_count ? STORAGE_NO_ROOM : STORAGE_MOVED);
}

enum storage_moved storage_fold_moves(const convert_t *c)
{
    storage_t *r = c->r;
    storage_saved_t s;
    enum storage_moved moved;

    fold_singles(c);
    for (uint32_t k = 0; k < c->count; k++)
        storage_visit_carriers(r, c->moves[k].from, retype,
            (void *)(uintptr_t)&c->moves[k]);
    moved = find_room(r, &s);
    if (moved != STORAGE_MOVED && s.sets)
        storage_put_back(r, &s);
    storage_forget_saved(&s);
    if (moved != STORAGE_MOVED) {
        forget_changed(r);
        forget_sets(r);
    }
    return (moved);
}
