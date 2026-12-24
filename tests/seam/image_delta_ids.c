/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static const char DRIFT[] = "drift:drift@0.1.0";
static const char IDLE[] = "test:ok@0.1.0";

void test_load_idle(host_t *h)
{
    bridge_artifact_t a;

    test_state_guarded(&a, IDLE, "ok");
    a.cfg.spawns = 256;
    host_load(h, &a);
}

void test_set_idle(host_t *h)
{
    h->cfg.budget.entities = 400;
    h->sink = test_print;
}

/* Takes 200 ids of a budget of 400 entities, and then asks 257. */
void test_spawn_last(host_t *h)
{
    static uint64_t ids[257];
    bridge_artifact_t a;
    int got[2];

    if (host_open(h))
        return;
    test_state_guarded(&a, IDLE, "ok");
    a.cfg.spawns = *h->arg ? BRIDGE_NONE : 256;
    host_load(h, &a);
    host_run_frames(h, 1);
    got[0] = bridge_spawn(h->w, IDLE, ids, *h->arg ? 0 : 200);
    host_run_frames(h, 1);
    got[1] = bridge_spawn(h->w, IDLE, ids, *h->arg ? 1 : 257);
    printf("spawned %d, then %d\n", got[0], got[1]);
    host_close(h);
}

void test_module_delta(host_t *h)
{
    uint32_t since = 0;
    bridge_world_t *server = test_join_drift(h, &since, true, nullptr);
    uint64_t sum[2] = { 0, 1 };
    uint64_t id = 0;
    int64_t len[3] = {};
    uint8_t *at[2] = {};

    if (server && !strncmp(h->arg, "spawn", 5)) {
        printf("spawned %d\n", bridge_spawn(server, DRIFT, &id, 1));
        host_run_frames_unsaid(server, strcmp(h->arg, "spawn") ? 17 : 1);
    } else if (server)
        printf("moved %d\n", test_move_one(h, server));
    if (server) {
        at[0] = test_take_delta(server, since, &len[0]);
        at[1] = test_take_whole(server, &len[1]);
        len[2] = test_section_len(at[1], len[1], 40, 9);
        printf("applied %d, ", at[0] ? bridge_apply_image(h->w, at[0],
            (uint64_t)len[0]) : -1);
        (void)bridge_checksum(server, &sum[0]);
        (void)bridge_checksum(h->w, &sum[1]);
        printf("same sum %s, same image %s, the modules hold %lld bytes, "
            "%lld in an image\n", sum[0] == sum[1] ? "yes" : "no",
            test_same_image(server, h->w) ? "yes" : "no",
            (long long)test_section_len(at[0], len[0], 56, 9),
            (long long)len[2]);
    }
    free(at[0]);
    free(at[1]);
    host_close(h);
    h->w = server;
    host_close(h);
}
