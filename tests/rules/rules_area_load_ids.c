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
** The module fails after its workers are made, as it states a loss of no name.
*/

static const char SPLIT_ID[] = "sliced:sliced@0.1.0";
static const char *const NO_LOSS[1] = { "none:Gone.x" };

typedef struct {
    host_t h;
    bridge_range_t range;
    bridge_artifact_t a;
} ral_ids_t;

/* A world where the module ran and went, so some free ids are used ones. */
static bool open_ids(ral_ids_t *s, uint32_t trial, uint64_t draw,
    rules_try_t *t)
{
    rules_rng_t r = { draw };

    *s = (ral_ids_t){ .range = { "sliced:sliced", 60 + rules_below(&r, 9),
        130 } };
    ral_init(&s->h);
    s->h.cfg.threads = 4;
    s->h.cfg.ranges = trial & 1 ? &s->range : nullptr;
    s->h.cfg.range_count = trial & 1;
    ral_state(&s->a, SPLIT_ID, "sliced-get");
    s->a.cfg.split = trial & 2 ? 3 : 1;
    s->a.cfg.spawns = 16 + rules_below(&r, 20);
    s->a.cfg.reloadable = BRIDGE_TRUE;
    s->a.cfg.hot_reload = BRIDGE_TRUE;
    return (ral_create(&s->h, t) && (!bridge_load(s->h.w, &s->a)
        || ral_why(t, "no first load: %s", ral_last_error()))
        && (!ral_frame(s->h.w) || ral_why(t, "no frame")));
}

static bool refuse_load(ral_ids_t *s, rules_try_t *t)
{
    rules_bytes_t was;
    rules_bytes_t now = {};

    if (bridge_unload(s->h.w, SPLIT_ID))
        return (ral_why(t, "no unload: %s", ral_last_error()));
    was = rules_take(s->h.w, -1);
    s->a.cfg.losses = NO_LOSS;
    s->a.cfg.loss_count = 1;
    if (!bridge_load(s->h.w, &s->a))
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

    s->a.cfg.losses = NO_LOSS;
    s->a.cfg.loss_count = 1;
    if (!bridge_reload(s->h.w, &s->a, 1))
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
    static const char *const KINDS[4] = { "loads", "loads in a range",
        "split loads", "split loads in a range" };
    uint64_t draw = t->seed * 0x9e3779b97f4a7c15ull ^ 0x1d5ull;
    static ral_ids_t s[2];
    uint32_t seen[4] = {};
    bool ok = true;

    for (uint32_t trial = 0; ok && trial < 8; trial++) {
        ok = open_ids(&s[0], trial, draw + trial, t)
            && open_ids(&s[1], trial, draw + trial, t)
            && (trial < 4 ? refuse_load(&s[0], t)
            : refuse_reload(&s[0], &s[1], t));
        seen[trial % 4] += ok;
        ral_close(&s[0].h);
        ral_close(&s[1].h);
    }
    if (ok)
        ral_reach("ids", t, KINDS, seen, 4);
    return (!t->why[0]);
}
