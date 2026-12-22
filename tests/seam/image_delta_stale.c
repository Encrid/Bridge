/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static void try_last(bridge_world_t *w, uint8_t *delta, int64_t len)
{
    uint64_t sum[2] = { 0, 1 };

    (void)bridge_checksum(w, &sum[0]);
    printf("applied %d\n", delta ? bridge_apply_image(w, delta,
        (uint64_t)len) : -1);
    (void)bridge_checksum(w, &sum[1]);
    printf("unchanged %s\n", sum[0] == sum[1] ? "yes" : "no");
    free(delta);
}

static void stale(host_t *h, bridge_world_t *server, uint32_t since)
{
    int64_t len[2] = {};
    uint8_t *older;
    uint8_t *newer;

    if (strcmp(h->arg, "now"))
        host_run_frames_unsaid(server, 1);
    older = test_take_delta(server, since, &len[0]);
    (void)bridge_set_system(server, 0, false);
    newer = test_take_delta(server, since, &len[1]);
    printf("newer applied %d\n", newer && strcmp(h->arg, "older")
        ? bridge_apply_image(h->w, newer, (uint64_t)len[1]) : -1);
    free(newer);
    try_last(h->w, older, len[0]);
}

static void back(host_t *h, bridge_world_t *server, uint32_t since)
{
    int64_t len[2] = {};
    uint8_t *save = test_take_whole(server, &len[0]);
    uint8_t *delta;

    host_run_frames_unsaid(server, 3);
    delta = test_take_delta(server, since, &len[1]);
    printf("forward applied %d\n", delta ? bridge_apply_image(h->w, delta,
        (uint64_t)len[1]) : -1);
    free(delta);
    since = (uint32_t)bridge_read_tick(h->w);
    printf("server back %d\n", save ? bridge_apply_image(server, save,
        (uint64_t)len[0]) : -1);
    free(save);
    if (!strcmp(h->arg, "back-on"))
        host_run_frames_unsaid(server, 4);
    delta = test_take_delta(server, since, &len[1]);
    try_last(h->w, delta, len[1]);
}

static void other(host_t *h, uint32_t since)
{
    bridge_world_t *client = h->w;
    bridge_artifact_t a;
    int64_t len = 0;
    uint8_t *delta = nullptr;

    h->cfg.backend_count = 2;
    if (!host_open(h)) {
        test_state_guarded(&a, "drift:drift@0.1.0", "drift");
        a.cfg.spawns = 1600;
        host_load(h, &a);
        test_state_guarded(&a, "test:pinned@0.1.0", "pinned");
        if (strcmp(h->arg, "same"))
            host_load(h, &a);
        host_run_frames_unsaid(h->w, 2);
        delta = test_take_delta(h->w, since, &len);
        host_close(h);
    }
    h->w = client;
    try_last(h->w, delta, len);
}

void test_stale_delta(host_t *h)
{
    uint32_t since = 0;
    bridge_world_t *server = test_join_drift(h, &since, true);

    if (server && (!strcmp(h->arg, "stale") || !strcmp(h->arg, "now")
        || !strcmp(h->arg, "older")))
        stale(h, server, since);
    else if (server && !strncmp(h->arg, "back", 4))
        back(h, server, since);
    else if (server)
        other(h, since);
    host_close(h);
    h->w = server;
    host_close(h);
}
