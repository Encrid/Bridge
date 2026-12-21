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

    const char *trip = strstr(h->arg, "trip");
    const char *work = strstr(h->arg, "work");

    h->cfg.threads = 4;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (strstr(h->arg, "tight"))
        h->cfg.budget.tables = 1;
    if (strstr(h->arg, "track"))
        h->cfg.track_changes = BRIDGE_TRUE;
    if (host_open(h) || len >= sizeof(name))
        return;
    memcpy(name, h->arg, len);
    test_state_guarded(&a, "sliced:sliced@0.1.0", name);
    a.cfg.split = (uint8_t)atoi(gap + 1);
    a.cfg.spawns = 16;
    if (trip)
        a.cfg.max_system_failures = atoi(trip + 4);
    if (work)
        a.cfg.work_limit = atoi(work + 4);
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

static void open_kept(host_t *h, int64_t share)
{
    bridge_artifact_t a;
    bridge_artifact_t n;

    h->cfg.threads = 4;
    if (host_open(h))
        return;
    test_state_guarded(&a, "sliced:sliced@0.1.0", "sliced-keep");
    a.cfg.split = 3;
    a.cfg.spawns = 16;
    a.cfg.persistent = 64;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
    test_state_guarded_minting(&n, "game:namer@0.1.0", "namer");
    n.cfg.persistent = 64;
    host_load(h, &n);
    a.cfg.persistent = share;
    if (share)
        host_reload(h, &a);
}

void test_apply_split(host_t *h)
{
    bridge_world_t *server;
    bridge_module_usage_row_t row[2] = {};
    int64_t len = 0;
    uint8_t *image;

    open_kept(h, strcmp(h->arg, "grown") ? 64 : 512);
    server = h->w;
    host_run_frames_unsaid(server, 2);
    image = test_take_whole(server, &len);
    open_kept(h, 0);
    if (image)
        printf("applied %d\n", bridge_apply_image(h->w, image,
            (uint64_t)len));
    host_run_frames(h, 3);
    (void)bridge_module_usage(h->w, row, 2);
    printf("share %lld\n", (long long)row[0].persistent);
    host_close(h);
    h->w = server;
    free(image);
    host_close(h);
}
