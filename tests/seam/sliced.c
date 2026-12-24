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

constexpr uint32_t SPLIT_SEEDS = 8;

static uint32_t split_errors;
static uint32_t split_slices;

static void hear_split(void *ud, const bridge_record_t *r)
{
    (void)ud;
    split_errors += r->level <= BRIDGE_ERR;
    if (r->system && !strcmp(r->system, "walk") && r->text && r->len == 5
        && !memcmp(r->text, "slice", 5) && r->arg[0] < 32)
        split_slices |= 1u << r->arg[0];
}

static const char *split_once(host_t *h, uint32_t seed, bool skip)
{
    host_t s;
    host_t c;
    int64_t len = 0;
    uint8_t *image;
    bridge_module_usage_row_t row[2][2] = {};
    uint64_t share = 128u + 64u * (seed % 8u);
    const char *wrong = nullptr;
    int frames = 1 + (int)(seed % 3u);

    host_init(&s, 0, nullptr);
    s.kept = h->kept;
    s.sink = hear_split;
    host_init(&c, 0, nullptr);
    c.kept = h->kept;
    c.sink = hear_split;
    open_kept(&s, (int64_t)share);
    host_run_frames_unsaid(s.w, 2);
    image = s.w ? test_take_whole(s.w, &len) : nullptr;
    open_kept(&c, 0);
    if (!image || !c.w || (!skip && bridge_apply_image(c.w, image,
        (uint64_t)len)))
        wrong = "the image of the grown share is refused";
    if (!wrong) {
        host_run_frames_unsaid(s.w, frames);
        split_slices = 0;
        host_run_frames_unsaid(c.w, frames);
        (void)bridge_module_usage(s.w, row[0], 2);
        (void)bridge_module_usage(c.w, row[1], 2);
        wrong = row[0][0].persistent != share ? "the server does not have "
            "the share it asked" : row[1][0].persistent != share ? "the "
            "client does not have the share of the server" : split_errors
            ? "a slice or a system failed" : split_slices != 7 ? "the "
            "client did not run each of the 3 slices" : nullptr;
    }
    free(image);
    if (c.w)
        (void)bridge_destroy(c.w);
    if (s.w)
        (void)bridge_destroy(s.w);
    return (wrong);
}

/*
** A client that applies the image of a server whose share grew past 1 slice
** has the share of the server, and each slice runs: after the same frames
** both have the share that the server asked, the client runs each of the 3
** slices, and no slice fails. The sum is not claimed, because the module
** keeps its frame count outside the image. Each seed grows the share to a
** size of its own and runs frames of its own. The false variant skips the
** image.
*/
void test_split_join(host_t *h)
{
    bool skip = h->arg && !strcmp(h->arg, "skip");
    uint32_t failed = 0;
    uint32_t reached = 0;
    const char *wrong;

    for (uint32_t seed = 1; seed <= SPLIT_SEEDS; seed++) {
        split_errors = 0;
        wrong = split_once(h, seed, skip);
        reached += !wrong;
        failed += wrong != nullptr;
        if (wrong)
            printf("split: seed %u: FAIL: %s\n", seed, wrong);
    }
    printf("split: reached grown share %u\n", reached);
    printf("split: seeds 1 to %u: %u failed\n", SPLIT_SEEDS, failed);
}
