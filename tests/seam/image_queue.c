/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static const char QUEUED[] = "queued:queued@0.1.0";

static const char *const SEEN[1] = { "seen:Seen" };

static void open_queued(host_t *h, int frames)
{
    bridge_artifact_t a;

    h->cfg.budget.sparse_sets = 2;
    h->cfg.table_keep = 4;
    if (host_open(h))
        return;
    test_state_guarded(&a, QUEUED, "queued");
    a.cfg.spawns = 64;
    a.cfg.read = SEEN;
    a.cfg.read_count = 1;
    host_load(h, &a);
    for (int i = 0; i < frames; i++)
        (void)bridge_run_phase(h->w, "update");
}

static uint8_t *widen_start(uint8_t *image, int64_t *len)
{
    static const uint32_t MATCH[3] = { 2, 1, 1 };
    uint8_t *out = malloc((size_t)*len + 8u);
    size_t head = 40;
    uint64_t body;

    for (uint32_t k = 1; k < 10; k++) {
        memcpy(&body, image + head + 8, 8);
        head += 16u + ((body + 7u) & ~7ull);
    }
    if (out) {
        memcpy(out, image, head + 40u);
        memcpy(out + head + 32u, MATCH, 4);
        memcpy(out + head + 40u, MATCH + 1, 8);
        memcpy(out + head + 48u, image + head + 40u, (size_t)*len - head - 40u);
        *len += 8;
        memcpy(out + 24, len, 8);
        body = 0;
        memcpy(&body, out + head + 8u, 8);
        body += 8u;
        memcpy(out + head + 8u, &body, 8);
    }
    free(image);
    return (out);
}

void test_queue_image(host_t *h)
{
    bridge_world_t *server;
    int64_t len = 0;
    uint8_t *image;
    uint64_t sum[2] = { 0, 1 };

    open_queued(h, 2);
    server = h->w;
    image = test_take_whole(h->w, &len);
    open_queued(h, 0);
    (void)bridge_checksum(h->w, &sum[0]);
    if (image && !strcmp(h->arg, "termless"))
        image = widen_start(image, &len);
    if (image && !strcmp(h->arg, "empty"))
        test_empty_queue(image, &len);
    if (image)
        printf("applied %d\n", bridge_apply_image(h->w, image,
            (uint64_t)len));
    (void)bridge_checksum(h->w, &sum[1]);
    if (!strcmp(h->arg, "termless"))
        printf("unchanged %s\n", sum[0] == sum[1] ? "yes" : "no");
    if (!strcmp(h->arg, "drained")) {
        host_run_frames_unsaid(server, 1);
        host_run_frames_unsaid(h->w, 1);
    }
    (void)bridge_run_phase(server, "update");
    (void)bridge_run_phase(h->w, "update");
    (void)bridge_checksum(server, &sum[0]);
    (void)bridge_checksum(h->w, &sum[1]);
    printf("same sum after a frame %s\n", sum[0] == sum[1] ? "yes" : "no");
    host_close(h);
    h->w = server;
    free(image);
    host_close(h);
}

static void open_post(host_t *h, bool run)
{
    bridge_artifact_t a;

    if (host_open(h))
        return;
    test_state_guarded(&a, "post:post@0.1.0", "post");
    a.cfg.spawns = 8;
    host_load(h, &a);
    if (run)
        (void)bridge_run_phase(h->w, "update");
}

void test_peak_image(host_t *h)
{
    bridge_world_t *server;
    int64_t len = 0;
    uint8_t *image;
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    open_post(h, true);
    server = h->w;
    image = test_take_whole(h->w, &len);
    open_post(h, false);
    if (image && !strcmp(h->arg, "empty"))
        test_empty_messages(image, &len);
    if (image)
        printf("applied %d\n", bridge_apply_image(h->w, image,
            (uint64_t)len));
    (void)bridge_usage(h->w, &used, &most);
    printf("messages %lld, most %lld\n", (long long)used.messages,
        (long long)most.messages);
    host_close(h);
    h->w = server;
    free(image);
    host_close(h);
}
