/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "pool_rules.h"

/* The last job of the meeting wakes the others. Tells if all came. */
static bool meet(pool_step_t *j)
{
    pool_play_t *y = j->play;
    const uint64_t most = y->wrong == WRONG_SHORT ? OS_SECOND / 64
        : 60 * OS_SECOND;

    if (atomic_fetch_add(&y->arrived, 1) + 1 < y->meeting)
        os_event_wait(j->met, most);
    else
        for (uint32_t i = 0; i < y->count; i++)
            if (y->jobs[i].meets && &y->jobs[i] != j)
                os_event_set(y->jobs[i].met);
    return (atomic_load(&y->arrived) >= y->meeting);
}

static void run_step(void *arg)
{
    pool_step_t *j = arg;
    volatile uint32_t spent = 0;

    atomic_fetch_add(&j->runs, 1);
    j->on_caller = pool_rules_is_caller();
    j->turn = atomic_fetch_add(&j->play->turns, 1);
    if (j->meets)
        j->came = meet(j);
    while (spent < j->spins)
        spent = spent + 1;
    atomic_fetch_add(&j->ends, 1);
}

static bool fail(const pool_play_t *y, uint32_t job, const char *why)
{
    if (!y->quiet)
        printf("model: seed %llu: FAIL: %u workers, job %u of %u, %u meet: "
            "%s\n", (unsigned long long)y->seed, y->workers, job, y->count,
            y->meeting, why);
    return (false);
}

/*
** The jobs of the caller came in the order of the batch, and each before a
** job that the caller took of the others. Alone, the caller ran each one.
*/
static bool judge_order(const pool_play_t *y)
{
    const bool alone = y->count < 2 || !y->workers;
    int64_t last = -1;

    for (uint32_t i = 0; i < y->count; i++) {
        const pool_step_t *j = &y->jobs[i];

        if (!j->on_caller && (alone || j->pinned))
            return (fail(y, i, "it did not run on the caller"));
        if (!alone && !j->pinned)
            continue;
        if (j->turn < last)
            return (fail(y, i, "it ran before a job that is before it"));
        last = j->turn;
    }
    for (uint32_t i = 0; !alone && i < y->count; i++)
        if (y->jobs[i].on_caller && !y->jobs[i].pinned
            && y->jobs[i].turn < last)
            return (fail(y, i, "the caller took it before its own jobs"));
    return (true);
}

static bool judge(const pool_play_t *y)
{
    for (uint32_t i = 0; i < y->count; i++) {
        const pool_step_t *j = &y->jobs[i];

        if (atomic_load(&j->runs) != 1)
            return (fail(y, i, "it did not run 1 time"));
        if (atomic_load(&j->ends) != 1)
            return (fail(y, i, "the run returned before its end"));
        if (j->meets && !j->came)
            return (fail(y, i, "a job that it waits for did not run"));
    }
    return (judge_order(y));
}

static void forget(pool_play_t *y)
{
    atomic_store(&y->arrived, 0);
    atomic_store(&y->turns, 0);
    for (uint32_t i = 0; i < y->count; i++) {
        atomic_store(&y->jobs[i].runs, 0);
        atomic_store(&y->jobs[i].ends, 0);
        y->jobs[i].came = false;
        y->jobs[i].on_caller = false;
    }
}

/*
** The claim of the pool counts each take of a job, also one that finds none.
** The caller has 1 of these in a run, and so has each worker that woke. A
** worker that woke late for the last run can come 1 time more.
*/
static bool judge_takes(const pool_play_t *y, pool_t *p, uint32_t round)
{
    uint32_t most = 1;

    if (y->count < 2 || !y->workers)
        return (true);
    for (uint32_t i = 0; i < y->count; i++)
        most += !y->jobs[i].pinned || y->wrong == WRONG_FREE;
    if (y->idle && !round)
        os_event_wait(p->done, OS_SECOND / 1000);
    for (uint32_t i = 0; y->wrong == WRONG_AWAKE && i <= y->workers; i++)
        pool_run_taken(p);
    most += round ? 2 * y->workers
        : y->workers < y->count - 1 ? y->workers : y->count - 1;
    return ((uint32_t)atomic_load(&p->claim) <= most
        || fail(y, 0, "a worker with no job does not sleep"));
}

/* Runs the batch in each round on 1 pool, and judges each round. */
bool pool_rules_play(pool_play_t *y)
{
    void *jobs[RULES_JOBS];
    uint8_t pinned[RULES_JOBS];
    const pool_batch_t batch = { run_step, jobs, pinned, y->count };
    pool_t *p = pool_create(y->workers, y->count, POOL_TEST_STACK);
    bool ok = p != nullptr;

    if (!p)
        return (fail(y, 0, "no pool"));
    for (uint32_t i = 0; i < y->count; i++) {
        jobs[i] = &y->jobs[i];
        pinned[i] = y->jobs[i].pinned && y->wrong != WRONG_FREE;
    }
    if (y->wrong == WRONG_TWICE && y->count > 1)
        jobs[1] = jobs[0];
    for (uint32_t i = 0; ok && i < y->rounds; i++) {
        forget(y);
        pool_run(p, &batch);
        ok = judge(y) && judge_takes(y, p, i);
    }
    pool_destroy(p);
    return (ok);
}
