/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_area_load.h"

/*
** The rule of the ids and of the arena of a refused call: a refused load
** leaves the image of the world as it was, with its free ids. The bytes that
** it wrote in the arena show in no later load. After a refused reload and 1 frame,
** the image is that of a twin that ran the frame alone. It holds with and
** without a range, and with and without workers that hold ids of their own.
** A refused bridge_spawn or bridge_spawn_in leaves the image as it was too.
** In a group, the first module starts and the second one fails. The flag
** names 1 kind of trial.
** The module fails after its workers are made, as it states a loss of no name.
*/

constexpr uint32_t IDS_EACH = 4;

enum { IDS_LOAD, IDS_RELOAD, IDS_GROUP, IDS_SPAWN, IDS_KINDS };

static const char *const KINDS[IDS_KINDS] = { "load", "reload", "group",
    "spawn" };

static const char SPLIT_ID[] = "sliced:sliced@0.1.0";
static const char OTHER_ID[] = "sliced:other@0.1.0";
static const bridge_order_t ORDER[4] = {
    { "sliced:sliced:seed", "sliced:other:seed" },
    { "sliced:sliced:seed", "sliced:other:walk" },
    { "sliced:sliced:walk", "sliced:other:seed" },
    { "sliced:sliced:walk", "sliced:other:walk" }
};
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
    ral_state(a, id, "sliced-keep");
    a->cfg.split = trial & 2 ? 3 : 1;
    a->cfg.spawns = 16 + rules_below(r, 20);
    a->cfg.persistent = 256;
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
    s->h.cfg.order = ORDER;
    s->h.cfg.order_count = 4;
    s->h.cfg.ranges = trial & 1 ? &s->range : nullptr;
    s->h.cfg.range_count = trial & 1;
    s->count = trial / IDS_EACH == IDS_GROUP ? 2 : 1;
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

/*
** The module holds all its ids but 1, and asks for 1 more than it can get.
** With a range, the host first takes each id of it that is free.
*/
static bool refuse_module_spawn(ral_ids_t *s, rules_try_t *t)
{
    static uint64_t ids[256];
    uint32_t most = (uint32_t)s->a[0].cfg.spawns;
    uint32_t asked = s->h.cfg.range_count ? most : most + 1;
    rules_bytes_t was;
    rules_bytes_t now;

    if (bridge_spawn(s->h.w, SPLIT_ID, ids, 1))
        return (ral_why(t, "no spawn: %s", ral_last_error()));
    for (int took = 0; s->h.cfg.range_count && !took;)
        took = bridge_spawn_in(s->h.w, 0, ids, 1);
    was = rules_take(s->h.w, -1);
    if (!bridge_spawn(s->h.w, SPLIT_ID, ids, asked))
        (void)ral_why(t, "the module gave %u ids", asked);
    now = rules_take(s->h.w, -1);
    (void)rules_same(was, now, t, "after a refused spawn of a module");
    free(was.at);
    free(now.at);
    return (!t->why[0]);
}

/* The module fills bytes of its arena, and then states a loss of no name. */
static void state_refused(bridge_artifact_t *a, const char *id,
    const bridge_artifact_t *from)
{
    ral_state(a, id, "sliced-fill");
    a->cfg.split = from->cfg.split;
    a->cfg.spawns = from->cfg.spawns + 16;
    a->cfg.persistent = from->cfg.persistent + 64;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    a->cfg.losses = NO_LOSS;
    a->cfg.loss_count = 1;
}

/* Claims that the images of both worlds are the same. */
static bool same_twin(ral_ids_t *s, ral_ids_t *twin, rules_try_t *t,
    const char *what)
{
    rules_bytes_t was = rules_take(twin->h.w, -1);
    rules_bytes_t now = rules_take(s->h.w, -1);

    (void)rules_same(was, now, t, what);
    free(was.at);
    free(now.at);
    return (!t->why[0]);
}

static bool refuse_load(ral_ids_t *s, rules_try_t *t)
{
    bridge_artifact_t bad;
    rules_bytes_t was;
    rules_bytes_t now = {};

    if (bridge_unload(s->h.w, SPLIT_ID))
        return (ral_why(t, "no unload: %s", ral_last_error()));
    if (!refuse_spawn(s, t))
        return (false);
    was = rules_take(s->h.w, -1);
    state_refused(&bad, SPLIT_ID, &s->a[0]);
    if (!bridge_load(s->h.w, &bad))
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
    uint32_t last = s->count - 1;

    state_refused(&s->a[last], last ? OTHER_ID : SPLIT_ID, &twin->a[last]);
    if (!bridge_reload(s->h.w, s->a, s->count))
        return (ral_why(t, "a reload that states a loss of no name loaded"));
    if (ral_frame(s->h.w) || ral_frame(twin->h.w))
        return (ral_why(t, "no frame after a refused reload"));
    return (same_twin(s, twin, t, "after a refused reload and 1 frame"));
}

/*
** The same load after a refused one, and in a twin that refused none. The 2
** worlds share the statics of the module, which init sets, so each world runs
** its frame before the other one loads.
*/
static bool load_after(ral_ids_t *s, ral_ids_t *twin, rules_try_t *t)
{
    if (!refuse_load(s, t))
        return (false);
    if (bridge_unload(twin->h.w, SPLIT_ID) || !refuse_spawn(twin, t)
        || bridge_load(twin->h.w, twin->a) || ral_frame(twin->h.w)
        || bridge_load(s->h.w, s->a) || ral_frame(s->h.w))
        return (ral_why(t, "no load after a refused one: %s",
            ral_last_error()));
    return (same_twin(s, twin, t, "after a refused load and a good one"));
}

static bool run_kind(ral_ids_t *s, uint32_t kind, rules_try_t *t)
{
    if (kind == IDS_LOAD)
        return (load_after(&s[0], &s[1], t));
    if (kind == IDS_SPAWN)
        return (refuse_module_spawn(&s[0], t));
    return (refuse_reload(&s[0], &s[1], t));
}

bool rules_ids(rules_try_t *t)
{
    uint64_t draw = t->seed * 0x9e3779b97f4a7c15ull ^ 0x1d5ull;
    static ral_ids_t s[2];
    uint32_t seen[IDS_KINDS] = {};
    uint32_t kind;
    bool ok = true;

    for (uint32_t trial = 0; ok && trial < IDS_KINDS * IDS_EACH; trial++) {
        kind = trial / IDS_EACH;
        seen[kind] += t->flag && strcmp(t->flag, KINDS[kind]);
        if (t->flag && strcmp(t->flag, KINDS[kind]))
            continue;
        ok = open_ids(&s[0], trial, draw + trial, t)
            && open_ids(&s[1], trial, draw + trial, t)
            && run_kind(s, kind, t);
        seen[kind] += ok;
        ral_close(&s[0].h);
        ral_close(&s[1].h);
    }
    if (ok)
        ral_reach("ids", t, KINDS, seen, IDS_KINDS);
    return (!t->why[0]);
}
