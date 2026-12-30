/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "block.h"
#include "bridge_cut.h"

static void finish_barrier(bridge_world_t *w)
{
    module_t *m;

    w->turns = 0;
    schedule_clear_triggered(w);
    block_sort_work(w);
    schedule_account(w);
    m = w->work;
    while (m) {
        block_drain(w, m);
        m = m->next_work;
    }
    if (!BRIDGE_CUT(idle_works))
        block_keep_work(w);
    if (BRIDGE_CUT(barrier_takes))
        free(malloc(1));
    w->barriers++;
}

void block_barrier_once(bridge_world_t *w)
{
    if (w->trace)
        schedule_trace_barrier(w, BRIDGE_TRACE_BEGIN);
    block_apply(w, true);
    schedule_run(w, w->phase_count);
    finish_barrier(w);
    if (w->trace)
        schedule_trace_barrier(w, BRIDGE_TRACE_END);
}

bool block_has_queued(const bridge_world_t *w)
{
    const module_t *m = w->work;

    while (m && !m->queue_len)
        m = m->next_work;
    return (m != nullptr);
}

void block_barrier_passes(bridge_world_t *w)
{
    bool short_ = BRIDGE_CUT(chain_passes);
    uint32_t passes = 1 + short_;

    while (passes < w->observer_passes && block_has_queued(w)) {
        block_barrier_once(w);
        passes++;
    }
}

void block_barrier(bridge_world_t *w)
{
    block_barrier_once(w);
    block_barrier_passes(w);
}
