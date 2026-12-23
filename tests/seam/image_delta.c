/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

uint8_t *test_take_delta(bridge_world_t *w, uint32_t since, int64_t *len)
{
    uint8_t *at;

    *len = bridge_take_delta(w, since, (bridge_buffer_t){});
    at = *len > 0 ? malloc((size_t)*len) : nullptr;
    if (at && bridge_take_delta(w, since, (bridge_buffer_t){ at,
        (uint64_t)*len }) != *len)
        *len = -1;
    return (at);
}

/*
** Both worlds run in this one process. The tests backend opens the module by
** its path at each compile, so the system gives both the same loaded copy,
** and they share its statics. BB-Native opens a fresh copy at each compile.
** So after the client loads, the churn of the server destroys the last id of
** the client, which is dead in the server, and the record of that barrier
** counts it. Each seam case runs on the tests backend, so the record comes
** on each system, and the 3 rows of the refills of bridge_take_delta claim it.
*/
bridge_world_t *test_join_drift(host_t *h, uint32_t *since, bool join,
    const char *file)
{
    bridge_artifact_t a;
    bridge_world_t *server = nullptr;
    int64_t len = 0;
    uint8_t *image = nullptr;
    const char *arg = h->arg ? h->arg : "";
    bool bag = !strcmp(arg, "bag") || !strcmp(arg, "shake");
    bool lists = !strncmp(arg, "list", 4) || !strncmp(arg, "spot", 4)
        || !strncmp(arg, "stir", 4) || bag;
    bool refs = !strncmp(arg, "ref", 3);
    const char *variant = file ? file : refs ? "drift-refs"
        : !lists ? "drift" : bag ? "drift-lists-bag"
        : strcmp(arg, "stir-all") ? "drift-lists" : "drift-lists-all";

    h->cfg.track_changes = BRIDGE_TRUE;
    h->cfg.budget.heap = lists ? 65536 : h->cfg.budget.heap;
    h->cfg.budget.direct_indexed = lists ? 1 : h->cfg.budget.direct_indexed;
    h->cfg.budget.references = refs ? 1024 : h->cfg.budget.references;
    for (int i = 0; i < 2 && !host_open(h); i++) {
        test_state_guarded(&a, "drift:drift@0.1.0", variant);
        a.cfg.spawns = !strcmp(variant, "drift-edge") ? 1100
            : strcmp(variant, "drift-few") ? 1600 : 32;
        a.cfg.persistent = strncmp(arg, "share", 5) ? a.cfg.persistent : 64;
        host_load(h, &a);
        if (!strncmp(arg, "spawn", 5))
            test_load_idle(h);
        if (!server) {
            host_run_frames_unsaid(h->w, 1);
            server = h->w;
            *since = (uint32_t)bridge_read_tick(server);
            image = test_take_whole(server, &len);
        }
    }
    if (image && join)
        printf("joined %d\n", bridge_apply_image(h->w, image,
            (uint64_t)len));
    free(image);
    return (server);
}

static void step(bridge_world_t *server, bridge_world_t *client,
    uint32_t *since, int *counts, bool apply)
{
    int64_t len = 0;
    int64_t whole = bridge_take_image(server, (bridge_buffer_t){});
    uint8_t *delta;
    uint64_t sum[2] = { 0, 1 };

    host_run_frames_unsaid(server, 1);
    delta = test_take_delta(server, *since, &len);
    counts[3] += bridge_take_delta(server, *since, (bridge_buffer_t){
        (uint8_t *)sum, 16 }) == len && !sum[0] && sum[1] == 1;
    *since = (uint32_t)bridge_read_tick(server);
    counts[0] += delta && apply && !bridge_apply_image(client, delta,
        (uint64_t)len);
    (void)bridge_checksum(server, &sum[0]);
    (void)bridge_checksum(client, &sum[1]);
    counts[1] += sum[0] == sum[1];
    counts[2] += len > 0 && len < whole;
    free(delta);
}

static void say_refused(host_t *h, bridge_world_t *server, uint32_t since)
{
    int64_t len = 0;
    uint8_t *delta;
    uint64_t sum[2] = { 0, 1 };

    if (!strcmp(h->arg, "changed"))
        (void)bridge_set_system(h->w, 0, false);
    host_run_frames_unsaid(server, 1);
    delta = test_take_delta(server, since, &len);
    (void)bridge_checksum(h->w, &sum[0]);
    if (delta && !strcmp(h->arg, "twice"))
        printf("applied %d\n", bridge_apply_image(h->w, delta,
            (uint64_t)len));
    (void)bridge_checksum(h->w, &sum[0]);
    if (delta)
        printf("applied %d\n", bridge_apply_image(h->w, delta,
            (uint64_t)len));
    (void)bridge_checksum(h->w, &sum[1]);
    printf("unchanged %s\n", sum[0] == sum[1] ? "yes" : "no");
    free(delta);
}

void test_chain_delta(host_t *h)
{
    uint32_t since = 0;
    bridge_world_t *server = test_join_drift(h, &since,
        strcmp(h->arg, "fresh"), nullptr);
    bool chain = !strcmp(h->arg, "chain") || !strcmp(h->arg, "skip");
    int counts[4] = {};

    for (int i = 0; server && chain && i < 4; i++)
        step(server, h->w, &since, counts, i != 1 || strcmp(h->arg, "skip"));
    if (chain)
        printf("deltas applied %d, same sum %d, smaller than the image %d, "
            "sized into a short buffer %d\n", counts[0], counts[1],
            counts[2], counts[3]);
    else if (server)
        say_refused(h, server, since);
    host_close(h);
    h->w = server;
    host_close(h);
}
