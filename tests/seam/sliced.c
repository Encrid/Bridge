/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

void test_run_sliced(host_t *h)
{
    bridge_artifact_t a;
    char name[32] = {};
    const char *gap = strchr(h->arg, ' ');
    size_t len = gap ? (size_t)(gap - h->arg) : 0;

    h->cfg.threads = 4;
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
