/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <time.h>

#include "cases.h"

static void wait_past(double seconds)
{
    struct timespec t0;
    struct timespec t1;
    double spent = 0;

    timespec_get(&t0, TIME_UTC);
    while (spent < seconds) {
        timespec_get(&t1, TIME_UTC);
        spent = (double)(t1.tv_sec - t0.tv_sec)
            + (double)(t1.tv_nsec - t0.tv_nsec) / 1e9;
    }
}

void test_gap_failures(host_t *h)
{
    bridge_artifact_t a;
    long long gap = 0;
    int frames = 0;
    double wait = 0;

    (void)sscanf(h->arg, "%lld %d %lf", &gap, &frames, &wait);
    h->cfg.failure_gap = (int32_t)gap;
    if (host_open(h))
        return;
    test_state_guarded_minting(&a, "test:flaky@0.1.0", "flaky-always");
    a.cfg.spawns = BRIDGE_NONE;
    a.cfg.max_system_failures = BRIDGE_NO_LIMIT;
    host_load(h, &a);
    host_run_frames(h, frames);
    if (wait > 0) {
        wait_past(wait);
        host_run_frames(h, 1);
    }
    host_close(h);
}
