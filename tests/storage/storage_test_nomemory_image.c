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

static const char *const SEEN[1] = { "seen:Seen" };

static bridge_artifact_t queued_state(int64_t share)
{
    bridge_artifact_t a = storage_test_state(BUILT_DIR "/queued" BUILT_SUFFIX,
        64, 1 << 20, 1 << 20);

    a.cfg.identity = "queued:queued@0.1.0";
    a.cfg.read = SEEN;
    a.cfg.read_count = 1;
    a.cfg.persistent = share;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    return (a);
}

bridge_world_t *storage_test_open_queued(storage_test_t *t, int frames,
    bool grow, bool reload)
{
    bridge_artifact_t a = queued_state(grow ? 16 : BRIDGE_NONE);
    bridge_artifact_t b = storage_test_state(BUILT_DIR "/ticker" BUILT_SUFFIX,
        8, 1 << 20, 1 << 20);
    bridge_world_t *w = bridge_create(&t->cfg, storage_test_hear_memory, t);

    b.cfg.identity = "game:ticker@0.1.0";
    b.cfg.persistent = 16;
    if (!w || bridge_load(w, &a) || (grow && bridge_load(w, &b)))
        return (w);
    a = queued_state(64);
    if (reload && bridge_reload(w, &a, 1))
        printf("not reloaded\n");
    for (int i = 0; i < frames; i++)
        (void)bridge_run_phase(w, "update");
    return (w);
}

uint8_t *storage_test_take_whole(bridge_world_t *w, int64_t *len)
{
    uint8_t *at;

    *len = w ? bridge_take_image(w, (bridge_buffer_t){ nullptr, 0 }) : -1;
    at = *len > 0 ? malloc((size_t)*len) : nullptr;
    if (at && bridge_take_image(w, (bridge_buffer_t){ at, (uint64_t)*len })
        != *len) {
        free(at);
        at = nullptr;
    }
    return (at);
}

enum storage_test_end storage_test_image_live(storage_test_t *t)
{
    bool grow = !strcmp(t->what, "nomemoryimagegrow");
    bridge_world_t *server;
    int64_t len = 0;
    uint8_t *image;
    int done[2] = { -1, -1 };

    t->cfg.phases = UPDATE;
    t->cfg.phase_count = 1;
    t->cfg.budget.entities = 4096;
    t->cfg.budget.sparse_sets = 2;
    server = storage_test_open_queued(t, 2, grow, grow);
    image = storage_test_take_whole(server, &len);
    t->w = storage_test_open_queued(t, 0, grow, false);
    if (image && t->w)
        done[0] = bridge_apply_image(t->w, image, (uint64_t)len);
    (void)bridge_destroy(t->w);
    t->w = bridge_create(&t->cfg, storage_test_hear_memory, t);
    if (image && t->w)
        done[1] = bridge_seed_image(t->w, image, (uint64_t)len);
    (void)bridge_destroy(server);
    free(image);
    printf("applied %d, seeded %d\n", done[0], done[1]);
    return (STORAGE_TEST_DONE);
}
