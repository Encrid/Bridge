/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"
#include "schedule.h"

static void sync_worker(module_t *k)
{
    const module_t *m = k->main;
    constexpr size_t from = offsetof(bridge_header_t, queries);
    constexpr size_t room = offsetof(bridge_header_t, changes_left);
    constexpr size_t rest = offsetof(bridge_header_t, settings);

    k->access_at = m->access_at;
    k->declared_count = m->declared_count;
    if (k->published == m->published)
        return;
    memcpy(k->priv + from, m->priv + from, room - from);
    memcpy(k->priv + rest, m->priv + rest, sizeof(bridge_header_t) - rest);
    memcpy(k->priv + m->spans, m->priv + m->spans, m->spans_len);
    k->published = m->published;
}

void schedule_hand_slices(schedule_pass_t *pass, const schedule_job_t *job)
{
    bridge_world_t *w = pass->w;
    schedule_job_t *jobs = w->run_slices;
    const module_t *m = job->m;
    module_t *k;

    for (uint32_t i = 0; i + 1u < m->split; i++) {
        k = m->workers[i];
        sync_worker(k);
        jobs[pass->slices] = (schedule_job_t){ k, job->list, job->count,
            job->phase, job->level };
        w->run_handed[pass->count] = &jobs[pass->slices];
        w->run_callers[pass->count] = (uint8_t)m->pinned;
        pass->slices++;
        pass->count++;
    }
}

static void fold_one(slice_t *into, slice_t *from)
{
    if (from->failed && !into->failed)
        memcpy(into->why, from->why, sizeof(into->why));
    into->failed |= from->failed;
    into->ended |= from->ended;
    into->again |= from->again;
    into->calls += from->calls;
    into->nanos += from->nanos;
    from->failed = 0;
    from->ended = 0;
    from->again = 0;
    from->calls = 0;
    from->nanos = 0;
}

void schedule_fold_slices(bridge_system_t *s)
{
    for (uint32_t i = 0; i < s->m->split; i++)
        fold_one(&s->one, &s->slices[i]);
}

int schedule_room_slices(bridge_world_t *w)
{
    size_t n = (size_t)w->max_systems + w->worker_count;
    void *handed = realloc(w->run_handed, n * sizeof(*w->run_handed));
    void *callers;
    void *slices;
    size_t jobs = n - w->worker_count * BRIDGE_CUT(slices_jobs);

    if (handed)
        w->run_handed = handed;
    callers = realloc(w->run_callers, n);
    if (callers)
        w->run_callers = callers;
    slices = realloc(w->run_slices, w->worker_count * sizeof(schedule_job_t));
    if (slices)
        w->run_slices = slices;
    if (!handed || !callers || !slices || !pool_make_room(w->pool,
        (uint32_t)jobs))
        return (1);
    return (storage_hold_runs(w->storage, (size_t)w->max_modules
        + w->worker_count));
}
