/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"
#include "module.h"

static_assert(offsetof(module_t, arena_at) < offsetof(module_t, owned)
    && offsetof(module_t, own_room) < offsetof(module_t, queue));

static void reset_runs(module_t *k)
{
    k->instance = nullptr;
    k->memory = nullptr;
    k->priv = nullptr;
    k->priv_reserve = 0;
    k->ring_tail = 0;
    k->id_count = 0;
    k->id_next = 0;
    k->ids_short = 0;
    k->ids_log = (ids_log_t){};
    k->queue_len = 0;
    k->marks = nullptr;
    k->mark_count = 0;
    k->mark_room = 0;
    k->mark_at = 0;
    k->published = ~k->published;
    memset(k->left, 0, sizeof(k->left));
    memset(&k->arena_at, 0, offsetof(module_t, queue)
        - offsetof(module_t, arena_at));
}

static void reset_links(module_t *k, module_t *m, uint8_t slice)
{
    k->workers = nullptr;
    k->main = m;
    k->slice = slice;
    k->working = false;
    k->linked = false;
    k->next = nullptr;
    k->next_work = nullptr;
    k->lender = nullptr;
    k->reloads = nullptr;
    k->refused = 0;
    k->running = nullptr;
    k->had_triggers = false;
    k->renewed = 0;
    k->changed_now = 0;
    k->fault_now = nullptr;
    k->reached = nullptr;
}

module_t *module_clone_worker(module_t *m, uint8_t slice)
{
    module_t *k = malloc(sizeof(*k));

    if (!k)
        return (nullptr);
    memcpy(k, m, sizeof(*k));
    reset_runs(k);
    reset_links(k, m, slice);
    k->ids = calloc((size_t)m->id_room + 1, sizeof(*k->ids));
    k->queue = malloc((size_t)m->queue_room + 1);
    if (k->ids && k->queue && abi_marks(k, 0))
        return (k);
    free(k->ids);
    free(k->queue);
    free(k->marks);
    free(k);
    return (nullptr);
}

static void drop_worker(bridge_world_t *w, module_t *k)
{
    const backend_api_t *api = &k->on->api;

    block_drop_work(w, k);
    storage_release(w->storage, k->ids + k->id_next, k->id_count - k->id_next);
    if (k->instance)
        api->instance_destroy(k->instance);
    if (k->memory)
        api->memory_release(k->memory);
    if (k->priv)
        os_release(k->priv, k->priv_reserve);
    free(k->ids);
    free(k->queue);
    free(k->marks);
    free(k);
}

void module_drop_workers(bridge_world_t *w, module_t *m)
{
    uint32_t i = 0;

    while (m->workers && i + 1u < m->split) {
        if (m->workers[i])
            drop_worker(w, m->workers[i]);
        i++;
    }
    if (m->workers && !BRIDGE_CUT(workers_stay))
        w->worker_count -= m->split - 1u;
    free(m->workers);
    m->workers = nullptr;
}
