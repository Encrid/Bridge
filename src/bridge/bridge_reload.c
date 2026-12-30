/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "reload.h"

void reload_retire(reloading_t *r)
{
    bridge_world_t *w = r->w;
    module_t *old = r->old;
    uint32_t i = 0;

    if (!(r->on->capabilities & BACKEND_SIDE_BY_SIDE))
        reload_end_old(r);
    while (i < w->system_count) {
        if (w->systems[i]->m == old)
            abi_park(w, w->systems[i]);
        i++;
    }
}

static void find_config(module_t *n)
{
    const declared_type_t *was = n->config;
    bool cut = BRIDGE_CUT(reload_config);

    n->config = nullptr;
    for (uint32_t i = 0; was && !cut && i < n->declared_count; i++)
        if (!strcmp(n->declared[i]->name, was->name))
            n->config = n->declared[i];
}

void reload_swap(reloading_t *r)
{
    bridge_world_t *w = r->w;
    module_t *old = r->old;
    module_t *n = r->n;

    module_drop_systems(w, old);
    find_config(n);
    module_release_types(w, old, true);
    module_drop_replaced(w);
    block_take_place(w, n, old);
    module_discard(w, old);
    (void)schedule_build(w, r->err.text, sizeof(r->err.text));
    w->layout_moved = 1;
}

static int start_new(reloading_t *r)
{
    bridge_world_t *w = r->w;
    module_start_t st = { r->a, r->demands, "reload" };
    backend_err_t *err = &r->err;

    r->n->reloads = r->old;
    if (module_start(r->n, &st, err))
        return (1);
    if (schedule_build(w, err->text, sizeof(err->text)))
        return (1);
    return (reload_move_rows(r, 1));
}

int bridge_reload_now(bridge_world_t *w, const bridge_artifact_t *a)
{
    reloading_t r = { .w = w, .a = a };

    if (reload_check_stop(&r, 1) || reload_check(&r)
        || reload_grow_shares(&r, 1))
        return (1);
    if (reload_apply_waiting(&r, 1) || reload_make_record(&r)) {
        reload_give_back(&r);
        return (1);
    }
    reload_retire(&r);
    reload_take_cursors(&r);
    reload_note_types(&r);
    if (start_new(&r))
        return (reload_fail(&r));
    reload_swap(&r);
    bridge_resume(w, r.n);
    block_barrier(w);
    return (0);
}
