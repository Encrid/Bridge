/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "cases.h"

void test_run_instant(host_t *h)
{
    bridge_artifact_t a;

    if (host_open(h))
        return;
    test_state_guarded(&a, "instant:instant@0.1.0", h->arg);
    a.cfg.spawns = 4;
    host_load(h, &a);
    host_run_frames(h, 3);
    host_close(h);
}
