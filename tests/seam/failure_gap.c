/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <time.h>

#include "cases.h"

static uint64_t test_time;

static uint64_t test_clock(void *ud)
{
    return (*(const uint64_t *)ud);
}

static void use_clock(host_t *h, double seconds)
{
    test_time = (uint64_t)(seconds * 1e9);
    h->cfg.clock = test_clock;
    h->cfg.clock_ud = &test_time;
}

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

static int open_flaky(host_t *h, long long gap, long long most)
{
    bridge_artifact_t a;

    h->cfg.failure_gap = (int32_t)gap;
    if (host_open(h))
        return (1);
    test_state_guarded_minting(&a, "test:flaky@0.1.0", "flaky-always");
    a.cfg.spawns = BRIDGE_NONE;
    a.cfg.max_system_failures = most;
    host_load(h, &a);
    return (0);
}

void test_gap_failures(host_t *h)
{
    long long gap = 0;
    int frames = 0;
    double ahead = 0;
    long long most = BRIDGE_NO_LIMIT;

    (void)sscanf(h->arg, "%lld %d %lf %lld", &gap, &frames, &ahead, &most);
    use_clock(h, 1);
    if (open_flaky(h, gap, most))
        return;
    host_run_frames(h, frames);
    if (ahead > 0) {
        test_time += (uint64_t)(ahead * 1e9);
        host_run_frames(h, 1);
    }
    host_close(h);
}

void test_gap_platform(host_t *h)
{
    long long gap = 0;
    double wait = 0;

    (void)sscanf(h->arg, "%lld %lf", &gap, &wait);
    if (open_flaky(h, gap, BRIDGE_NO_LIMIT))
        return;
    host_run_frames(h, 1);
    wait_past(wait);
    host_run_frames(h, 1);
    host_close(h);
}

void test_gap_clock_back(host_t *h)
{
    double at[3] = { 0, 0, 0 };

    (void)sscanf(h->arg, "%lf %lf %lf", &at[0], &at[1], &at[2]);
    use_clock(h, at[0]);
    if (open_flaky(h, 1000, BRIDGE_NO_LIMIT))
        return;
    for (int i = 0; i < 3; i++) {
        test_time = (uint64_t)(at[i] * 1e9);
        host_run_frames(h, 1);
    }
    host_close(h);
}

void test_gap_barred(host_t *h)
{
    bridge_artifact_t a;
    long long gap = 0;
    int frames = 0;
    double ahead = 0;

    (void)sscanf(h->arg, "%lld %d %lf", &gap, &frames, &ahead);
    use_clock(h, 1);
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
    if (ahead > 0) {
        test_time += (uint64_t)(ahead * 1e9);
        host_run_frames(h, 1);
    }
    host_close(h);
}
