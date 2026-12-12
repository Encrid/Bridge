/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "cases.h"

static void run_place(host_t *h, const char *variant)
{
    bridge_artifact_t a;

    h->cfg.budget.heap = 4096;
    if (host_open(h))
        return;
    test_state_guarded(&a, "place:place@0.1.0", variant);
    a.cfg.spawns = 16;
    host_load(h, &a);
    host_run_frames(h, 4);
    host_unload(h, "place:place@0.1.0");
    host_close(h);
}

void test_hold_place(host_t *h)
{
    run_place(h, "place");
    run_place(h, h->arg);
}
