/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "reload.h"

static void put_ids(module_t *old, const module_t *n, uint32_t taken)
{
    uint32_t given = taken - old->lent;

    memcpy(old->ids + old->id_next, n->ids + old->lent,
        given * sizeof(*n->ids));
    memcpy(old->ids + old->id_next + given, n->ids + old->id_next,
        (old->lent - old->id_next) * sizeof(*n->ids));
    old->id_next += given;
}

static void put_share(module_t *old, module_t *n, const reload_taken_t *taken)
{
    range_t *owned = old->owned;

    old->owned = n->owned;
    n->owned = owned;
    old->own_count = n->own_count;
    old->own_next = taken->next;
    old->own_room = n->own_room;
    old->arena_share = n->arena_share;
    old->arena_at = taken->at;
    old->arena_left = taken->left;
}

reload_taken_t reload_get_taken(const module_t *n)
{
    return ((reload_taken_t){ n->id_next, n->own_next, n->arena_at,
        n->arena_left });
}

void reload_return_cursors(reloading_t *r, const reload_taken_t *taken)
{
    if (!r->old->lender)
        return;
    if (r->old->ids && !BRIDGE_CUT(ids_unreturned))
        put_ids(r->old, r->n, taken->ids);
    r->old->lender = nullptr;
    r->old->lent = 0;
    if (!r->kept && !BRIDGE_CUT(reload_keeps))
        return;
    put_share(r->old, r->n, taken);
    r->extra = 0;
    r->in_place = false;
}
