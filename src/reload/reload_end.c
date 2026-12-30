/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi.h"
#include "bridge_cut.h"
#include "bridge_inside.h"
#include "reload.h"

void reload_end_old(reloading_t *r)
{
    module_t *old = r->old;

    module_shut_down(r->w, old);
    if (old->instance)
        r->on->api.instance_destroy(old->instance);
    if (old->image)
        r->on->api.module_destroy(old->image);
    old->instance = nullptr;
    old->image = nullptr;
    r->ended = true;
}

static void show_olds(bridge_world_t *w, uint32_t from, bool olds)
{
    declared_type_t *c;

    if (from == w->type_count || BRIDGE_CUT(reload_shows_new))
        return;
    for (uint32_t i = from; i < w->type_count; i++) {
        c = w->types[i];
        c->superseded = olds;
        if (c->replaces)
            c->replaces->superseded = !olds;
    }
    abi_list_types(w);
}

static void deafen(reloading_t *reloads, uint32_t count, bool deaf)
{
    for (uint32_t i = 0; i < count; i++)
        reloads[i].n->deaf = deaf && !BRIDGE_CUT(reload_hears);
}

static void end_beside(reloading_t *r)
{
    const reload_taken_t was = reload_get_taken(r->n);

    r->old->lender = r->n;
    r->old->lent = was.ids;
    reload_end_old(r);
    r->kept = was.next != r->n->own_next || was.left != r->n->arena_left;
}

int reload_end_olds(reloading_t *reloads, uint32_t count)
{
    bridge_world_t *w = reloads->w;

    deafen(reloads, count, true);
    show_olds(w, reloads->types_from, true);
    for (uint32_t i = 0; i < count; i++)
        end_beside(&reloads[i]);
    show_olds(w, reloads->types_from, false);
    deafen(reloads, count, false);
    return (reload_check_ended(reloads, count));
}
