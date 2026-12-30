/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "reload.h"

void reload_undo(reloading_t *r)
{
    bridge_world_t *w = r->w;
    module_t *n = r->n;
    const reload_taken_t taken = reload_get_taken(n);

    module_shut_down_new(w, n);
    module_drop_systems(w, n);
    reload_return_cursors(r, &taken);
    module_release_types(w, n, false);
    n->id_count = 0;
    if (!r->ended || BRIDGE_CUT(ended_ids) || (BRIDGE_CUT(ended_member)
        && r->old->regrouping && r->old->place))
        storage_give_ids(w->storage, n);
    reload_give_back(r);
    module_discard(w, n);
}

static void keep_old(bridge_world_t *w)
{
    uint32_t i = 0;

    while (i < w->system_count) {
        abi_unpark(w, w->systems[i]);
        i++;
    }
}

static void stop_old(bridge_world_t *w, module_t *old)
{
    say_t about = { old, nullptr, BRIDGE_ERR };

    module_drop_systems(w, old);
    old->stopped = 1;
    say_about(w, &about, "module '%s' is stopped: its reload failed after "
        "its old instance had been shut down. What it declared is kept",
        old->identity);
    if (old->on_error == BRIDGE_FAIL)
        bridge_stop(w, old->identity, "could not be reloaded");
}

void reload_undo_member(bridge_world_t *w, reloading_t *r)
{
    uint32_t i = 0;

    r->old->anew = nullptr;
    reload_undo(r);
    if (r->ended) {
        stop_old(w, r->old);
        return;
    }
    while (i < w->system_count) {
        if (w->systems[i]->m == r->old)
            abi_unpark(w, w->systems[i]);
        i++;
    }
}

int reload_fail(reloading_t *r)
{
    bridge_world_t *w = r->w;
    const char *id = r->a->cfg.identity;
    bool cut = BRIDGE_CUT(refail_unpublished);

    if (r->n->priv)
        block_drain(w, r->n);
    say_error(w, "module '%s' was not reloaded: %s", id, r->err.text);
    reload_undo(r);
    if (!r->ended)
        keep_old(w);
    else
        stop_old(w, r->old);
    (void)schedule_build(w, r->err.text, sizeof(r->err.text));
    if (r->ended & !cut) {
        w->layout_moved = 1;
        block_barrier(w);
    }
    return (1);
}
