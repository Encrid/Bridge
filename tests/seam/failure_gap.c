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
    long long most = BRIDGE_NO_LIMIT;

    (void)sscanf(h->arg, "%lld %d %lf %lld", &gap, &frames, &wait, &most);
    h->cfg.failure_gap = (int32_t)gap;
    if (host_open(h))
        return;
    test_state_guarded_minting(&a, "test:flaky@0.1.0", "flaky-always");
    a.cfg.spawns = BRIDGE_NONE;
    a.cfg.max_system_failures = most;
    host_load(h, &a);
    host_run_frames(h, frames);
    if (wait > 0) {
        wait_past(wait);
        host_run_frames(h, 1);
    }
    host_close(h);
}

void test_gap_barred(host_t *h)
{
    bridge_artifact_t a;
    long long gap = 0;
    int frames = 0;
    double wait = 0;

    (void)sscanf(h->arg, "%lld %d %lf", &gap, &frames, &wait);
    h->cfg.failure_gap = (int32_t)gap;
    if (host_open(h))
        return;
    test_load_built(h, "game:stamp5@0.1.0", STAMP5_PATH, 8);
    host_state_built(&a, "view:reaper@0.1.0", REAPER_PATH);
    a.cfg.read = TEST_GAME;
    a.cfg.read_count = 1;
    a.cfg.max_system_failures = BRIDGE_NO_LIMIT;
    host_load(h, &a);
    host_run_frames(h, frames);
    if (wait > 0) {
        wait_past(wait);
        host_run_frames(h, 1);
    }
    host_close(h);
}
