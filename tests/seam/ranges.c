/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char ME[] = "shown:shown@0.1.0";

static void say_ids(const char *what, int result, const uint64_t *ids,
    uint32_t count)
{
    printf("%s %d:", what, result);
    for (uint32_t i = 0; !result && i < count; i++)
        printf(" %u/%u", (uint32_t)ids[i], (uint32_t)(ids[i] >> 32));
    printf("\n");
}

static int destroy(host_t *h, uint64_t id)
{
    bridge_edit_t e = { BRIDGE_EDIT_DESTROY, 0, id, nullptr };

    return (bridge_write(h->w, ME, &e, 1));
}

static void spawn_module(host_t *h)
{
    uint64_t ids[8] = {};
    uint32_t count = 4;

    say_ids("module", bridge_spawn(h->w, ME, ids, count), ids, count);
    say_ids("more", bridge_spawn(h->w, ME, ids + 4, 1), ids + 4, 1);
    printf("destroyed %d\n", destroy(h, ids[1]));
    say_ids("again", bridge_spawn(h->w, ME, ids, 1), ids, 1);
}

static void spawn_host(host_t *h)
{
    uint64_t ids[4] = {};
    uint64_t two[2] = { 1ull << 32 | 64, 1ull << 32 | 64 };
    bridge_budget_t used = {};

    say_ids("in", bridge_spawn_in(h->w, 1, ids, 4), ids, 4);
    say_ids("words", bridge_spawn_in(h->w, 2, ids, 2), ids, 2);
    say_ids("none", bridge_spawn_in(h->w, 2, ids, 1), ids, 1);
    say_ids("zero", bridge_spawn_in(h->w, 2, ids, 0), ids, 0);
    printf("destroyed %d %d\n", destroy(h, 1ull << 32 | 63),
        destroy(h, 1ull << 32 | 64));
    say_ids("at", bridge_spawn_at(h->w, (uint64_t[1]){ 5ull << 32 | 63 }, 1),
        ids, 0);
    printf("taken %d, held %d, common %d, zero %d, top %d, twice %d\n",
        bridge_spawn_at(h->w, (uint64_t[1]){ 5ull << 32 | 63 }, 1),
        bridge_spawn_at(h->w, (uint64_t[1]){ 1ull << 32 | 3 }, 1),
        bridge_spawn_at(h->w, (uint64_t[1]){ 1ull << 32 | 2 }, 1),
        bridge_spawn_at(h->w, (uint64_t[1]){ 64 }, 1),
        bridge_spawn_at(h->w, (uint64_t[1]){ 0xFFFFFFFFull << 32 | 64 }, 1),
        bridge_spawn_at(h->w, two, 2));
    printf("no list %d %d, no range %d, none %d\n",
        bridge_spawn_at(h->w, nullptr, 1), bridge_spawn_in(h->w, 0, nullptr,
        1), bridge_spawn_in(h->w, 4, ids, 1), bridge_spawn_at(h->w, ids, 0));
    say_ids("back", bridge_spawn_in(h->w, 1, ids, 1), ids, 1);
    (void)destroy(h, 1ull << 32 | 65);
    say_ids("short", bridge_spawn_in(h->w, 1, ids, 2), ids, 2);
    say_ids("last", bridge_spawn_in(h->w, 1, ids, 1), ids, 1);
    say_ids("word", bridge_spawn_in(h->w, 3, ids, 1), ids, 1);
    printf("far %d\n", bridge_spawn_at(h->w,
        (uint64_t[1]){ 1ull << 32 | 0xFFFFFFF0u }, 1));
    (void)bridge_usage(h->w, &used, nullptr);
    printf("entities %llu\n", (unsigned long long)used.entities);
}

void test_ranges(host_t *h)
{
    bridge_artifact_t a;
    bridge_range_t ranges[4] = { { "shown:shown", 3, 8 },
        { nullptr, 62, 4 }, { nullptr, 66, 2 }, { nullptr, 120, 8 } };

    if (!strcmp(h->arg, "common"))
        ranges[0].module = "game:other";
    h->cfg.ranges = ranges;
    h->cfg.range_count = 4;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (host_open(h))
        return;
    host_state_guarded(&a, ME, "shown");
    a.cfg.spawns = strcmp(h->arg, "small") ? 4 : 9;
    a.cfg.persistent = 256;
    host_load(h, &a);
    if (strcmp(h->arg, "host"))
        spawn_module(h);
    else
        spawn_host(h);
    host_close(h);
}
