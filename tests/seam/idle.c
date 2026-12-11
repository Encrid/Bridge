/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

void test_run_changed(host_t *h)
{
    bridge_artifact_t a;
    char file[32] = "";
    char track[8] = "";

    if (sscanf(h->arg, "%31s %7s", file, track) != 2)
        return;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.track_changes = strcmp(track, "on") ? BRIDGE_FALSE : BRIDGE_TRUE;
    if (host_open(h))
        return;
    test_state_guarded(&a, "chg:changed@0.1.0", file);
    a.cfg.spawns = 4;
    host_load(h, &a);
    host_run_frames(h, 6);
    host_close(h);
}

void test_run_either(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.budget.sparse_sets = 1;
    if (host_open(h))
        return;
    test_state_guarded(&a, "or:either@0.1.0", h->arg);
    a.cfg.spawns = 8;
    host_load(h, &a);
    host_run_frames(h, 5);
    host_close(h);
}

void test_run_pair(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.budget.sparse_sets = 2;
    h->cfg.track_changes = BRIDGE_TRUE;
    if (host_open(h))
        return;
    test_state_guarded(&a, "two:pair@0.1.0", h->arg);
    a.cfg.spawns = 8;
    host_load(h, &a);
    host_run_frames(h, 3);
    host_close(h);
}

void test_run_idler(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.budget.sparse_sets = 1;
    if (host_open(h))
        return;
    test_state_guarded(&a, "idle:idler@0.1.0", h->arg);
    a.cfg.spawns = 4;
    host_load(h, &a);
    host_run_frames(h, 4);
    host_close(h);
}
