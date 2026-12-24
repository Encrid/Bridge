/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "bridge_cut.h"
#include "module.h"

static int copy_main(module_t *k, backend_err_t *err)
{
    const module_t *m = k->main;
    bridge_slice_t *at = (bridge_slice_t *)(k->priv + BRIDGE_SLICE_AT);
    char reason[sizeof(err->text)];
    bool cut = BRIDGE_CUT(worker_slice);

    at->slice = (uint16_t)(k->slice * !cut);
    at->slices = m->split;
    if (!m->on->copy(k->instance, m->instance, err))
        return (0);
    snprintf(reason, sizeof(reason), "%s", err->text);
    return (module_fail(err, "its copy into worker %u failed: %.200s",
        k->slice, reason));
}

static int fill_ids(const module_t *m, module_t *k, backend_err_t *err)
{
    long long spawns = k->spawns;
    bool cut = BRIDGE_CUT(worker_ids);
    bool lacks;

    storage_mark_ids(m->w->storage, k);
    lacks = block_refill(m->w, k) && !m->reloads;
    if (!(lacks & !cut))
        return (0);
    if (k->range)
        return (module_fail(err, "its spawns of %lld for each of its %u "
            "slices do not fit in the free ids of [ranges] range %u", spawns,
            k->split, k->w->ranges[k->range - 1].slot));
    return (module_fail(err, "its spawns of %lld for each of its %u slices "
        "do not fit under [budget] entities of %u", spawns, k->split,
        k->w->entities));
}

static int make_worker(module_t *m, const bridge_module_config_t *cfg,
    uint8_t slice, backend_err_t *err)
{
    module_t *k = module_clone_worker(m, slice);

    m->workers[slice - 1] = k;
    if (!k)
        return (module_fail(err, "out of memory: there was none for its "
            "worker %u", slice));
    if (module_make_own(k, cfg, err) || copy_main(k, err)
        || fill_ids(m, k, err))
        return (1);
    for (uint32_t i = 0; i < m->system_count; i++) {
        if (!m->systems[i]->slices)
            continue;
        m->systems[i]->slices[slice].fn = m->on->api.instance_get_func(
            k->instance, m->systems[i]->name, err);
        if (!m->systems[i]->slices[slice].fn)
            return (1);
    }
    return (0);
}

static int give_slices(module_t *m)
{
    bridge_system_t *s;
    bool any = false;

    for (uint32_t i = 0; i < m->system_count; i++) {
        s = m->systems[i];
        if (!s->split)
            continue;
        s->slices = calloc(m->split, sizeof(*s->slices));
        if (!s->slices)
            return (-1);
        s->slices[0].fn = s->one.fn;
        any = true;
    }
    return (any);
}

int module_make_workers(module_t *m, const bridge_module_config_t *cfg,
    backend_err_t *err)
{
    int given;

    if (m->split < 2)
        return (0);
    given = give_slices(m);
    if (given > 0)
        m->workers = calloc(m->split - 1u, sizeof(*m->workers));
    if (m->workers)
        m->w->worker_count += m->split - 1u;
    if (given < 0 || (given > 0 && !m->workers)
        || (m->workers && schedule_room_slices(m->w)))
        return (module_fail(err, "out of memory: there was none for the "
            "slices of its systems"));
    for (uint8_t i = 1; given > 0 && i < m->split; i++) {
        if (make_worker(m, cfg, i, err))
            return (1);
    }
    return (0);
}
