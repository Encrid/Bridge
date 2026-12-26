/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_world.h"
#include "rules_kept.h"

constexpr uint32_t SLICES_ITEMS = 10;
constexpr uint32_t SLICES_MOST = 4;

static uint32_t get_sum(uint32_t slice, uint32_t slices)
{
    uint32_t sum = 0;

    for (uint32_t r = SLICES_ITEMS * slice / slices;
        r < SLICES_ITEMS * (slice + 1) / slices; r++)
        sum += r;
    return (sum);
}

static bool check_frame(world_run_t *a, uint32_t slices, bool last)
{
    uint32_t seen[SLICES_MOST] = {};
    const world_line_t *l;

    for (uint32_t j = 0; j < world_count_lines() && j < WORLD_LINES; j++) {
        l = world_get_line(j);
        if (l->len != 3 || memcmp(l->text, "sum", 3))
            continue;
        if (l->arg[0] >= slices)
            return (world_fail(a->t, "a sum of slice %u", l->arg[0]));
        seen[l->arg[0]]++;
        if (last && l->arg[1] != get_sum(l->arg[0], slices) + a->swap)
            return (world_fail(a->t, "slice %u of %u sums %u", l->arg[0],
                slices, l->arg[1]));
    }
    for (uint32_t s = 0; s < slices; s++)
        if (seen[s] != 1)
            return (world_fail(a->t, "slice %u of %u ran %u times in a "
                "frame", s, slices, seen[s]));
    return (true);
}

static bool load_sliced(world_run_t *a, uint32_t slices)
{
    bridge_artifact_t art;

    a->h.w = bridge_create(&a->h.cfg, a->h.sink, nullptr);
    if (!a->h.w)
        return (world_fail(a->t, "no world: %s", world_heard()));
    host_state_guarded(&art, "sliced:sliced@0.1.0", "sliced-get");
    art.cfg.split = (uint8_t)slices;
    art.cfg.spawns = 16;
    if (!bridge_load(a->h.w, &art))
        return (true);
    return (world_fail(a->t, "the module did not load: %s", world_heard()));
}

bool rules_slices(rules_try_t *t)
{
    world_run_t a = { .t = t, .r = { t->seed * 0x9e3779b97f4a7c15ull + 7 } };
    uint32_t slices = 2 + (uint32_t)(t->seed % (SLICES_MOST - 1));
    bool ok;

    a.swap = t->flag && !strcmp(t->flag, "swap");
    world_set_host(&a.h);
    a.h.cfg.threads = 1 + (uint32_t)(t->seed % 4);
    a.h.cfg.budget.sparse_sets = 1;
    a.h.cfg.budget.direct_indexed = 1;
    printf("slices: seed %llu: %u slices on %u threads\n",
        (unsigned long long)t->seed, slices, a.h.cfg.threads);
    ok = load_sliced(&a, slices);
    for (uint32_t f = 0; ok && f < 3; f++) {
        world_forget();
        host_run_frames_unsaid(a.h.w, 1);
        ok = f == 0 || check_frame(&a, slices, f == 2);
    }
    if (a.h.w)
        (void)bridge_destroy(a.h.w);
    return (ok && rules_shown(&a.r, t));
}
