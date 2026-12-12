/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cases.h"

void test_run_alone(host_t *h)
{
    bridge_artifact_t a;

    if (host_open(h))
        return;
    test_state_guarded(&a, "alone:alone@0.1.0", h->arg);
    a.cfg.spawns = 4;
    host_load(h, &a);
    host_run_frames(h, 3);
    host_close(h);
}

void test_run_beside(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.budget.sparse_sets = 1;
    if (host_open(h))
        return;
    test_state_guarded(&a, "idle:idler@0.1.0", "idler");
    a.cfg.spawns = 4;
    host_load(h, &a);
    test_state_guarded(&a, "alone:alone@0.1.0", "alone");
    a.cfg.spawns = 4;
    host_load(h, &a);
    host_close(h);
}

void test_run_reloaded(host_t *h)
{
    bridge_artifact_t a;

    if (host_open(h))
        return;
    test_state_guarded(&a, "alone:alone@0.1.0", "alone");
    a.cfg.spawns = 4;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
    host_run_frames(h, 1);
    printf("reloaded %d\n", bridge_reload(h->w, &a, 1));
    host_run_frames(h, 1);
    host_close(h);
}

void test_run_alone_checked(host_t *h)
{
    h->cfg.validate = BRIDGE_TRUE;
    test_run_alone(h);
}
