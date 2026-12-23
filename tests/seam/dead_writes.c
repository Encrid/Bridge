/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

void test_dead_writes(host_t *h)
{
    bridge_artifact_t a;
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    h->cfg.budget.heap = 4096;
    h->cfg.budget.tables = strcmp(h->arg, "deadwrite-drop") ? 64 : 1;
    if (host_open(h))
        return;
    test_state_guarded(&a, "deadwrite:deadwrite@0.1.0", h->arg);
    a.cfg.spawns = 8;
    host_load(h, &a);
    host_run_frames(h, 12);
    (void)bridge_usage(h->w, &used, &most);
    printf("heap in use %lld bytes, tables %u\n", (long long)used.heap,
        used.tables);
    host_close(h);
}
