/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "deadwrite:deadwrite@0.1.0";

/*
** The first write wakes the observer, whose resize of a dead entity waits in
** the queue. The second write counts only the edits of its own list.
*/
static void write_twice(host_t *h)
{
    uint64_t id = 0;
    bridge_edit_t e = { BRIDGE_EDIT_ATTACH, test_find_type(h,
        "deadwrite:Mark"), 0, nullptr };
    int got[3];

    got[0] = bridge_spawn(h->w, ME, &id, 1);
    e.id = id;
    got[1] = bridge_write(h->w, ME, &e, 1);
    got[2] = bridge_write(h->w, ME, &e, 1);
    printf("spawned %d, written %d and %d\n", got[0], got[1], got[2]);
}

void test_dead_writes(host_t *h)
{
    bridge_artifact_t a;
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    h->cfg.budget.heap = 4096;
    h->cfg.budget.tables = strcmp(h->arg, "deadwrite-drop") ? 64 : 1;
    if (host_open(h))
        return;
    test_state_guarded(&a, ME, h->arg);
    a.cfg.spawns = 8;
    host_load(h, &a);
    host_run_frames(h, 12);
    if (!strcmp(h->arg, "deadwrite-late"))
        write_twice(h);
    (void)bridge_usage(h->w, &used, &most);
    printf("heap in use %lld bytes, tables %u\n", (long long)used.heap,
        used.tables);
    host_close(h);
}
