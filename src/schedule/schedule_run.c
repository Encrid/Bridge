/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "schedule.h"

static void count_failure(bridge_world_t *w, bridge_system_t *s)
{
    say_held_t about = { { s->m, s, BRIDGE_ERR }, &s->gap, 0, 0 };
    module_t *m = s->m;
    bool reach = !BRIDGE_CUT(reach_failures);
    bool own = !BRIDGE_CUT(forgive_own);

    if ((!s->one.failed && s->failures) & own)
        s->failures--;
    if (!s->one.failed)
        return;
    s->failures++;
    if ((m->max_failures > 0 && s->failures >= m->max_failures
        && !m->reached) & reach)
        m->reached = s;
    say_gapped(w, &about, "%s '%s' failed: %s",
        s->observer ? "observer" : "system", s->name, s->one.why);
}

static void account_job(bridge_world_t *w, const schedule_job_t *job)
{
    bool now = BRIDGE_CUT(account_called);
    bool due;

    block_note_work(w, job->m);
    for (uint32_t i = 0; !job->m->main && i < job->count; i++) {
        due = schedule_is_due(job->list[i]);
        if (!job->list[i]->called | (now & !due))
            continue;
        if (job->list[i]->slices)
            schedule_fold_slices(job->list[i]);
        count_failure(w, job->list[i]);
        storage_count_written(w->storage, job->list[i]);
        storage_mark_written(w->storage, job->list[i]);
        job->list[i]->ran = true;
        job->list[i]->seen = w->ticks;
        schedule_note_asks(w, job->list[i]);
    }
}

void schedule_run_batch(schedule_pass_t *pass)
{
    bridge_world_t *w = pass->w;
    pool_batch_t batch = { schedule_run_job, w->run_handed, w->run_callers,
        pass->count };

    if (w->validate && !BRIDGE_CUT(validate_beside))
        pool_run_alone(&batch);
    else
        pool_run(w->pool, &batch);
    for (uint32_t k = 0; k < pass->count; k++)
        account_job(w, w->run_handed[k]);
    bridge_say_clock(w);
    pass->count = 0;
    pass->slices = 0;
    if (!BRIDGE_CUT(batch_unticked))
        storage_tick(w->storage);
}

static void run_jobs(schedule_pass_t *pass, uint32_t first)
{
    const bridge_world_t *w = pass->w;
    schedule_job_t *jobs = w->run_jobs;
    uint32_t k = first;
    uint32_t level;
    bool alone;

    while (k < w->job_count && jobs[k].phase == pass->phase) {
        level = jobs[k].level;
        alone = jobs[k].list[0]->exclusive;
        if (alone)
            block_barrier(pass->w);
        while (k < w->job_count && jobs[k].phase == pass->phase
            && jobs[k].level == level) {
            schedule_hand_job(pass, &jobs[k]);
            k++;
        }
        schedule_run_batch(pass);
        if (alone)
            block_barrier(pass->w);
    }
}

void schedule_run(bridge_world_t *w, uint32_t phase)
{
    schedule_pass_t pass = { .w = w, .phase = phase };

    if (phase == w->phase_count)
        schedule_run_triggered(&pass);
    else
        run_jobs(&pass, schedule_find_jobs(w, phase));
}
