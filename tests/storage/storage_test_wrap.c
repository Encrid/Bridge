/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage_marks.h"
#include "storage_test.h"

static const char *const UPDATE[1] = { "update" };

static bridge_world_t *open_ticker(storage_test_t *t, uint32_t tick)
{
    bridge_artifact_t a = storage_test_state(BUILT_DIR "/ticker" BUILT_SUFFIX,
        8, 1 << 20, 1 << 20);
    bridge_world_t *w = bridge_create(&t->cfg, storage_test_hear_memory, t);

    a.cfg.identity = "game:ticker@0.1.0";
    if (!w)
        return (nullptr);
    w->ticks = tick;
    if (bridge_load(w, &a))
        printf("wrap: not loaded\n");
    return (w);
}

static void say_changes(bridge_world_t *w, uint32_t since)
{
    bridge_changed_t items[16];
    int count = bridge_read_changes(w, since, items, 16);
    uint32_t tick = 0;
    bool found = false;

    while (tick < w->listed_count && strcmp(w->listed[tick]->name,
        "game:Tick"))
        tick++;
    for (int i = 0; i < count && i < 16; i++)
        found |= items[i].table && items[i].type == tick;
    printf("wrap: since %u, now %u, changed Tick %s\n", since, w->ticks,
        found ? "yes" : "no");
}

static void say_delta(storage_test_t *t, bridge_world_t *server,
    uint32_t since)
{
    int64_t len = bridge_take_delta(server, since, (bridge_buffer_t){});
    uint8_t *delta = len > 0 ? malloc((size_t)len) : nullptr;
    uint64_t sum[2] = { 0, 1 };
    int applied = -1;

    if (delta && bridge_take_delta(server, since, (bridge_buffer_t){ delta,
        (uint64_t)len }) == len)
        applied = bridge_apply_image(t->w, delta, (uint64_t)len);
    if (!strcmp(t->what, "wraplate"))
        (void)bridge_run_phase(server, "update");
    (void)bridge_checksum(server, &sum[0]);
    (void)bridge_checksum(t->w, &sum[1]);
    printf("wrap: delta applied %d, same sum %s\n", applied,
        sum[0] == sum[1] ? "yes" : "no");
    free(delta);
}

static void run_past_wrap(storage_test_t *t, bridge_world_t *server,
    uint32_t since)
{
    for (int i = 0; i < 4; i++)
        (void)bridge_run_phase(server, "update");
    if (!strcmp(t->what, "wrapnow"))
        since = (uint32_t)bridge_read_tick(server);
    say_changes(server, since);
    say_delta(t, server, since);
}

enum storage_test_end storage_test_wrap(storage_test_t *t)
{
    bridge_world_t *server;
    int64_t len = 0;
    uint8_t *image;
    uint32_t since;

    t->cfg.phases = UPDATE;
    t->cfg.phase_count = 1;
    t->cfg.track_changes = BRIDGE_TRUE;
    server = open_ticker(t, UINT32_MAX - 8u);
    if (!server)
        return (STORAGE_TEST_DONE);
    (void)bridge_run_phase(server, "update");
    since = (uint32_t)bridge_read_tick(server);
    image = storage_test_take_whole(server, &len);
    t->w = open_ticker(t, 0);
    if (image && t->w && !bridge_apply_image(t->w, image, (uint64_t)len))
        run_past_wrap(t, server, since);
    (void)bridge_destroy(server);
    free(image);
    return (STORAGE_TEST_DONE);
}

/* Gives 3 more entities the type of the ticker. */
static bool add_rows(bridge_world_t *w)
{
    static const char ME[] = "game:ticker@0.1.0";
    static const uint64_t VALUE[8] = {};
    uint64_t ids[3];
    bridge_edit_t e[3];
    uint32_t type = 0;

    while (type < w->listed_count && strcmp(w->listed[type]->name,
        "game:Tick"))
        type++;
    if (bridge_spawn(w, ME, ids, 3))
        return (false);
    for (uint32_t i = 0; i < 3; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, type, ids[i], VALUE };
    return (!bridge_write(w, ME, e, 3));
}

/*
** The tick goes on by half of its range after the marks, and then a table gets
** rows. So its stamps look older than its mark, which still takes its rows.
*/
enum storage_test_end storage_test_wrap_rows(storage_test_t *t)
{
    const row_mark_t *mark;
    const storage_t *r;
    bool same = true;

    t->cfg.phases = UPDATE;
    t->cfg.phase_count = 1;
    t->cfg.track_changes = BRIDGE_TRUE;
    t->w = open_ticker(t, 1000);
    if (!t->w || !storage_mark_rows(t->w->storage))
        return (STORAGE_TEST_FAILED);
    t->w->ticks += (1u << 31) + 16u;
    if (!add_rows(t->w))
        return (STORAGE_TEST_FAILED);
    (void)bridge_run_phase(t->w, "update");
    same = storage_mark_rows(t->w->storage);
    r = t->w->storage;
    for (uint32_t k = 1; k < r->table_high; k++) {
        mark = r->row_marks[k];
        same &= (mark ? mark->rows : 0) == r->tables[k].rows;
        printf("wrap: table %u has %u rows, marked %u\n", k,
            r->tables[k].rows, mark ? mark->rows : 0);
    }
    printf("wrap: each mark has the rows of its table: %s\n", same ? "yes"
        : "no");
    return (STORAGE_TEST_DONE);
}
