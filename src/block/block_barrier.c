/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "block.h"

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
    block_keep_work(w);
    w->barriers++;
    w->ticks++;
}

static void run_barrier(bridge_world_t *w)
{
    if (w->trace)
        schedule_trace_barrier(w, BRIDGE_TRACE_BEGIN);
    block_apply(w, true);
    schedule_run(w, w->phase_count);
    finish_barrier(w);
    if (w->trace)
        schedule_trace_barrier(w, BRIDGE_TRACE_END);
}

static bool has_queued(const bridge_world_t *w)
{
    const module_t *m = w->work;

    while (m && !m->queue_len)
        m = m->next_work;
    return (m != nullptr);
}

void block_barrier(bridge_world_t *w)
{
    uint32_t passes = 0;

    run_barrier(w);
    passes++;
    while (passes < w->observer_passes && has_queued(w)) {
        run_barrier(w);
        passes++;
    }
}
