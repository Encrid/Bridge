/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cases.h"

void test_hold_leave(host_t *h)
{
    bool many = !strcmp(h->arg, "many");
    bridge_artifact_t a;

    h->cfg.budget.heap = 4096;
    h->cfg.budget.sparse_sets = 2;
    if (host_open(h))
        return;
    test_state_guarded(&a, "leave:leave@0.1.0", many ? "leave-many" : "leave");
    a.cfg.spawns = 64;
    if (many)
        a.cfg.spans = 1024;
    host_load(h, &a);
    host_run_frames(h, 3);
    host_unload(h, "leave:leave@0.1.0");
    host_close(h);
}
