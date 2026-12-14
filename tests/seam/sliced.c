/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static const char *const READ[1] = { "shown:Pos" };

static void grant_shown(host_t *h, bridge_artifact_t *a)
{
    bridge_artifact_t s;

    if (!strstr(h->arg, "late") && !strstr(h->arg, "stale"))
        return;
    test_state_guarded(&s, "shown:shown@0.1.0", "shown");
    s.cfg.spawns = 8;
    s.cfg.persistent = 256;
    host_load(h, &s);
    a->cfg.read = READ;
    a->cfg.read_count = 1;
}

void test_run_sliced(host_t *h)
{
    bridge_artifact_t a;
    char name[32] = {};
    const char *gap = strchr(h->arg, ' ');
    size_t len = gap ? (size_t)(gap - h->arg) : 0;

    h->cfg.threads = 4;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (strstr(h->arg, "tight"))
        h->cfg.budget.tables = 1;
    if (host_open(h) || len >= sizeof(name))
        return;
    memcpy(name, h->arg, len);
    test_state_guarded(&a, "sliced:sliced@0.1.0", name);
    a.cfg.split = (uint8_t)atoi(gap + 1);
    a.cfg.spawns = 16;
    if (strstr(h->arg, "pinned"))
        a.cfg.pinned = BRIDGE_TRUE;
    if (strstr(h->arg, "alloc"))
        a.cfg.persistent = 64;
    grant_shown(h, &a);
    host_load(h, &a);
    host_run_frames(h, 3);
    host_close(h);
}

void test_run_sliced_reload(host_t *h)
{
    bridge_artifact_t a;

    if (host_open(h))
        return;
    test_state_guarded(&a, "sliced:sliced@0.1.0", "sliced");
    a.cfg.split = 3;
    a.cfg.spawns = 16;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
    host_run_frames(h, 2);
    printf("reloaded %d\n", bridge_reload(h->w, &a, 1));
    host_run_frames(h, 1);
    host_close(h);
}
