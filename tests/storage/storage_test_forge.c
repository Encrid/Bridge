/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage_test.h"

static const char *const UPDATE[1] = { "update" };

static const bridge_range_t OTHER = { "other:x", 200, 100 };

static uint8_t *saved_at[2];
static uint8_t saved[2][16];
static size_t saved_len[2];
static uint32_t saved_count;

void storage_test_forge_put(void *at, const void *bytes, size_t n)
{
    saved_at[saved_count] = at;
    saved_len[saved_count] = n;
    memcpy(saved[saved_count++], at, n);
    memcpy(at, bytes, n);
}

static uint8_t *take_forged(storage_test_t *t, bridge_world_t *w,
    int64_t *len)
{
    const char *what = t->what + 5;
    bool forged = false;
    uint8_t *image;

    if (w && strcmp(what, "good"))
        forged = storage_test_forge_queue(w->storage, what)
            || storage_test_forge_world(w->storage, what);
    printf("forged %s\n", forged ? "yes" : "no");
    image = storage_test_take_whole(w, len);
    while (saved_count--)
        memcpy(saved_at[saved_count], saved[saved_count],
            saved_len[saved_count]);
    saved_count = 0;
    return (image);
}

static void apply_forged(storage_test_t *t, const uint8_t *image,
    int64_t len)
{
    uint64_t sum[2] = {};
    bridge_budget_t used = {};
    bridge_budget_t most[2] = {};
    int done[2] = { -1, -1 };

    if (image && t->w) {
        (void)bridge_checksum(t->w, &sum[0]);
        (void)bridge_usage(t->w, &used, &most[0]);
        done[0] = bridge_apply_image(t->w, image, (uint64_t)len);
        (void)bridge_checksum(t->w, &sum[1]);
        (void)bridge_usage(t->w, &used, &most[1]);
    }
    (void)bridge_destroy(t->w);
    t->w = bridge_create(&t->cfg, storage_test_hear_memory, t);
    if (image && t->w)
        done[1] = bridge_seed_image(t->w, image, (uint64_t)len);
    printf("applied %d, seeded %d, unchanged %s, peaks kept %s\n", done[0],
        done[1], sum[0] == sum[1] ? "yes" : "no",
        memcmp(&most[0], &most[1], sizeof(most[0])) ? "no" : "yes");
}

enum storage_test_end storage_test_forge(storage_test_t *t)
{
    bool back = !strcmp(t->what, "forgeback");
    bridge_world_t *server;
    int64_t len = 0;
    uint8_t *image;

    t->cfg.phases = UPDATE;
    t->cfg.phase_count = 1;
    t->cfg.budget.entities = 4096;
    t->cfg.budget.sparse_sets = 2;
    t->cfg.budget.types = 40;
    t->cfg.ranges = &OTHER;
    t->cfg.range_count = 1;
    server = storage_test_open_queued(t, 2, back, false);
    image = take_forged(t, server, &len);
    t->w = storage_test_open_queued(t, 0, back, back);
    apply_forged(t, image, len);
    (void)bridge_destroy(server);
    free(image);
    return (STORAGE_TEST_DONE);
}
