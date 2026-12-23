/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "rules_area_load.h"

/*
** The rule of the ids of a refused call: a refused load leaves the image of
** the world as it was, with its free ids. After a refused reload and 1 frame,
** the image is that of a twin that ran the frame alone. It holds with and
** without a range, and with and without workers that hold ids of their own.
** A refused bridge_spawn_in leaves the image as it was too.
** In a group, the first module starts and the second one fails.
** The module fails after its workers are made, as it states a loss of no name.
*/

constexpr uint32_t IDS_LOADS = 4;
constexpr uint32_t IDS_GROUPS = 8;
constexpr uint32_t IDS_TRIALS = 12;

static const char SPLIT_ID[] = "sliced:sliced@0.1.0";
static const char OTHER_ID[] = "sliced:other@0.1.0";
static const char *const NO_LOSS[1] = { "none:Gone.x" };

typedef struct {
    host_t h;
    bridge_range_t range;
    bridge_artifact_t a[2];
    uint32_t count;
} ral_ids_t;

static void state_ids(bridge_artifact_t *a, const char *id, uint32_t trial,
    rules_rng_t *r)
{
    ral_state(a, id, "sliced-get");
    a->cfg.split = trial & 2 ? 3 : 1;
    a->cfg.spawns = 16 + rules_below(r, 20);
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

/* A world where the module ran and went, so some free ids are used ones. */
static bool open_ids(ral_ids_t *s, uint32_t trial, uint64_t draw,
    rules_try_t *t)
{
    rules_rng_t r = { draw };

    *s = (ral_ids_t){ .range = { "sliced:sliced", 60 + rules_below(&r, 9),
        250 } };
    ral_init(&s->h);
    s->h.cfg.threads = 4;
    s->h.cfg.ranges = trial & 1 ? &s->range : nullptr;
    s->h.cfg.range_count = trial & 1;
    s->count = trial < IDS_GROUPS ? 1 : 2;
    state_ids(&s->a[0], SPLIT_ID, trial, &r);
    state_ids(&s->a[1], OTHER_ID, trial, &r);
    if (!ral_create(&s->h, t))
        return (false);
    for (uint32_t i = 0; i < s->count; i++)
        if (bridge_load(s->h.w, &s->a[i]))
            return (ral_why(t, "no first load: %s", ral_last_error()));
    return (!ral_frame(s->h.w) || ral_why(t, "no frame"));
}

/* Fills the first word of the range, then asks for more than the range has. */
static bool refuse_spawn(ral_ids_t *s, rules_try_t *t)
{
    static uint64_t ids[256];
    uint32_t fill = 64 - s->range.first % 64;
    rules_bytes_t was;
    rules_bytes_t now;

    if (!s->h.cfg.range_count)
        return (true);
    if (bridge_spawn_in(s->h.w, 0, ids, fill))
        return (ral_why(t, "no spawn in the range: %s", ral_last_error()));
    was = rules_take(s->h.w, -1);
    if (!bridge_spawn_in(s->h.w, 0, ids, s->range.count))
        (void)ral_why(t, "a full range gave %u ids", s->range.count);
    now = rules_take(s->h.w, -1);
    (void)rules_same(was, now, t, "after a refused spawn");
    free(was.at);
    free(now.at);
    return (!t->why[0]);
}

static bool refuse_load(ral_ids_t *s, rules_try_t *t)
{
    rules_bytes_t was;
    rules_bytes_t now = {};

    if (bridge_unload(s->h.w, SPLIT_ID))
        return (ral_why(t, "no unload: %s", ral_last_error()));
    if (!refuse_spawn(s, t))
        return (false);
    was = rules_take(s->h.w, -1);
    s->a[0].cfg.losses = NO_LOSS;
    s->a[0].cfg.loss_count = 1;
    if (!bridge_load(s->h.w, s->a))
        (void)ral_why(t, "a load that states a loss of no name loaded");
    else {
        now = rules_take(s->h.w, -1);
        (void)rules_same(was, now, t, "after a refused load");
    }
    free(was.at);
    free(now.at);
    return (!t->why[0]);
}

static bool refuse_reload(ral_ids_t *s, ral_ids_t *twin, rules_try_t *t)
{
    rules_bytes_t was;
    rules_bytes_t now;

    s->a[s->count - 1].cfg.losses = NO_LOSS;
    s->a[s->count - 1].cfg.loss_count = 1;
    if (!bridge_reload(s->h.w, s->a, s->count))
        return (ral_why(t, "a reload that states a loss of no name loaded"));
    if (ral_frame(s->h.w) || ral_frame(twin->h.w))
        return (ral_why(t, "no frame after a refused reload"));
    was = rules_take(twin->h.w, -1);
    now = rules_take(s->h.w, -1);
    (void)rules_same(was, now, t, "after a refused reload and 1 frame");
    free(was.at);
    free(now.at);
    return (!t->why[0]);
}

bool rules_ids(rules_try_t *t)
{
    static const char *const KINDS[3] = { "loads", "reloads", "groups" };
    uint64_t draw = t->seed * 0x9e3779b97f4a7c15ull ^ 0x1d5ull;
    static ral_ids_t s[2];
    uint32_t seen[3] = {};
    bool ok = true;

    for (uint32_t trial = 0; ok && trial < IDS_TRIALS; trial++) {
        ok = open_ids(&s[0], trial, draw + trial, t)
            && open_ids(&s[1], trial, draw + trial, t)
            && (trial < IDS_LOADS ? refuse_load(&s[0], t)
            : refuse_reload(&s[0], &s[1], t));
        seen[trial / IDS_LOADS] += ok;
        ral_close(&s[0].h);
        ral_close(&s[1].h);
    }
    if (ok)
        ral_reach("ids", t, KINDS, seen, 3);
    return (!t->why[0]);
}
