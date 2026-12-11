/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "cases.h"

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
