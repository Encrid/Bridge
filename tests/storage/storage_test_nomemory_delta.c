/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "storage_test.h"

static const char *const UPDATE[1] = { "update" };

static uint8_t *take_delta(bridge_world_t *w, uint32_t since, int64_t *len)
{
    uint8_t *at;

    *len = w ? bridge_take_delta(w, since, (bridge_buffer_t){}) : -1;
    at = *len > 0 ? malloc((size_t)*len) : nullptr;
    if (at && bridge_take_delta(w, since, (bridge_buffer_t){ at,
        (uint64_t)*len }) != *len) {
        free(at);
        at = nullptr;
    }
    return (at);
}

static void say_delta(bridge_world_t *server, bridge_world_t *client,
    uint32_t since)
{
    int64_t len = 0;
    uint8_t *delta;
    uint64_t sum[4] = { 0, 1, 2, 3 };
    int done[2] = { -1, -1 };

    (void)bridge_run_phase(server, "update");
    (void)bridge_checksum(server, &sum[2]);
    delta = take_delta(server, since, &len);
    (void)bridge_checksum(server, &sum[3]);
    if (!delta) {
        printf("delta taken no, the server sums the same %s\n",
            sum[2] == sum[3] ? "yes" : "no");
        return;
    }
    (void)bridge_checksum(client, &sum[0]);
    if (delta)
        done[0] = bridge_apply_image(client, delta, (uint64_t)len);
    (void)bridge_checksum(client, &sum[1]);
    if (done[0] == 1)
        done[1] = bridge_apply_image(client, delta, (uint64_t)len);
    (void)bridge_checksum(client, &sum[2]);
    (void)bridge_checksum(server, &sum[3]);
    printf("delta applied %d, unchanged %s, then %d, same sum %s\n",
        done[0], done[0] != 1 || sum[0] == sum[1] ? "yes" : "no", done[1],
        sum[2] == sum[3] ? "yes" : "no");
    free(delta);
}

enum storage_test_end storage_test_delta_live(storage_test_t *t)
{
    bridge_world_t *server;
    int64_t len = 0;
    uint8_t *image;
    uint32_t since;

    t->cfg.phases = UPDATE;
    t->cfg.phase_count = 1;
    t->cfg.budget.entities = 4096;
    t->cfg.budget.sparse_sets = 2;
    t->cfg.track_changes = BRIDGE_TRUE;
    server = storage_test_open_queued(t, 2, false, false);
    since = server ? (uint32_t)bridge_read_tick(server) : 0;
    image = storage_test_take_whole(server, &len);
    t->w = storage_test_open_queued(t, 0, false, false);
    if (image && t->w && !bridge_apply_image(t->w, image, (uint64_t)len))
        say_delta(server, t->w, since);
    (void)bridge_destroy(server);
    free(image);
    return (STORAGE_TEST_DONE);
}
