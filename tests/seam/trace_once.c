/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "cases.h"

constexpr unsigned TEST_MEET = 2;
constexpr long TEST_MEET_MOST_S = 10;

static atomic_uint inside;
static atomic_uint most;
static atomic_uint begun;
static atomic_bool late;

/*
** On more than 1 thread, a begin waits until both runs began, or for 10 s.
** The pool wakes a worker for each job after the first, and a job of one
** thread can wait for a job of another: docs/intern/pool/pool_run.c.md,
** A run. So the second run begins while the first waits, whatever the time
** that the system takes to start a thread. A wait of 10 s breaks that rule,
** and the case says so. On 1 thread no run waits.
*/
static void meet(void)
{
    struct timespec now;
    struct timespec end;

    timespec_get(&end, TIME_UTC);
    end.tv_sec += TEST_MEET_MOST_S;
    do {
        if (atomic_load(&begun) >= TEST_MEET)
            return;
        timespec_get(&now, TIME_UTC);
    } while (now.tv_sec < end.tv_sec
        || (now.tv_sec == end.tv_sec && now.tv_nsec < end.tv_nsec));
    atomic_store(&late, true);
}

static void hear_at_once(void *ud, const bridge_trace_t *t)
{
    unsigned now;
    unsigned seen;

    if (t->barrier)
        return;
    if (t->step == BRIDGE_TRACE_END) {
        atomic_fetch_sub(&inside, 1);
        return;
    }
    atomic_fetch_add(&begun, 1);
    now = atomic_fetch_add(&inside, 1) + 1;
    seen = atomic_load(&most);
    while (now > seen && !atomic_compare_exchange_weak(&most, &seen, now))
        continue;
    if (ud)
        meet();
}

void test_trace_meet(host_t *h)
{
    atomic_store(&inside, 0);
    atomic_store(&most, 0);
    atomic_store(&begun, 0);
    atomic_store(&late, false);
    printf("set %d\n", bridge_set_trace(h->w, hear_at_once,
        h->cfg.threads > 1 ? h : nullptr));
}

unsigned test_trace_most(void)
{
    if (atomic_load(&late))
        printf("FAIL: the second run did not begin in 10 s while the first "
            "waited, so no worker took a job while a job of another thread "
            "waited\n");
    return (atomic_load(&most));
}

void test_trace_at_once(host_t *h)
{
    h->cfg.threads = (uint32_t)strtoul(h->arg, nullptr, 10);
    if (host_open(h))
        return;
    test_load_built(h, "test:sleep1@0.1.0", SLEEP1_PATH, BRIDGE_NONE);
    test_load_built(h, "test:sleep2@0.1.0", SLEEP2_PATH, BRIDGE_NONE);
    test_trace_meet(h);
    (void)bridge_run_phase(h->w, "update");
    printf("traced on %u thread(s): %u begins, at most %u at once\n",
        h->cfg.threads, atomic_load(&begun), test_trace_most());
    host_close(h);
}
