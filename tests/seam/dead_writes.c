/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "cases.h"

void test_dead_writes(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.budget.heap = 4096;
    if (host_open(h))
        return;
    test_state_guarded(&a, "deadwrite:deadwrite@0.1.0", h->arg);
    a.cfg.spawns = 8;
    host_load(h, &a);
    host_run_frames(h, 12);
    host_close(h);
}
