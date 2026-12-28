/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"
#include "rules_kept_exact.h"

constexpr uint32_t WORKERS_MADE = 6;
constexpr uint32_t WORKERS_SECTION = 8;

static const char SLICED[] = "sliced:sliced@0.1.0";

typedef struct {
    bridge_range_t ranges[2];
    uint32_t place;
    uint32_t split;
    uint32_t spawns;
    uint32_t room;
    bool ranged;
} workers_t;

static uint32_t shut;
static uint32_t whole;

/*
** Another module has a range too, before or after that of the slices. It begins
** past the most room of theirs, which is 5 times 41 ids from 8 on.
*/
static bool open_world(plan_world_t *w, workers_t *k)
{
    plan_forget();
    host_init(&w->h);
    w->h.cfg.backend_count = 1;
    k->ranges[k->place] = (bridge_range_t){ "sliced:sliced", 8, k->room };
    k->ranges[!k->place] = (bridge_range_t){ "pb:other", 216, 4 };
    w->h.cfg.ranges = k->ranged ? k->ranges : nullptr;
    w->h.cfg.range_count = k->ranged ? 2 : 0;
    if (!k->ranged)
        w->h.cfg.budget.entities = k->room + 1;
    w->h.w = bridge_create(&w->h.cfg, plan_hear, nullptr);
    return (w->h.w != nullptr);
}

/*
** A reload does not refuse for want of ids, as the old slices hold theirs
** until the new ones take over. Its own barrier fills each slice, before one
** of them runs.
*/
static bool judge_reload(plan_world_t *w, const bridge_artifact_t *a,
    uint32_t want, rules_try_t *t)
{
    bridge_budget_t used = {};
    const int got = bridge_reload(w->h.w, a, 1);

    (void)bridge_usage(w->h.w, &used, nullptr);
    if (!got && used.entities == want)
        return (true);
    return (kept_fail(t, "a reload of slices with %u ids gave %d with %llu "
        "ids: %s", want, got, (unsigned long long)used.entities,
        plan_heard.error));
}

/* The refusal of a load with no room for its spawns. */
static void say_where(const workers_t *k, char *where, size_t room)
{
    int at = snprintf(where, room, "its spawns of %u ", k->spawns);

    if (k->split > 1)
        at += snprintf(where + at, room - (size_t)at, "for each of its %u "
            "slices ", k->split);
    if (k->ranged)
        snprintf(where + at, room - (size_t)at, "do not fit in the free ids "
            "of [ranges] range %u", k->place);
    else
        snprintf(where + at, room - (size_t)at, "do not fit under [budget] "
            "entities of %u", k->room + 1);
}

/* Each slice holds its spawns after the load, or the load is refused. */
static bool judge(plan_world_t *w, const workers_t *k, rules_try_t *t)
{
    const uint32_t want = k->split * k->spawns;
    bridge_budget_t used = {};
    bridge_artifact_t a;
    char where[160];
    int got;

    say_where(k, where, sizeof(where));
    host_state_guarded(&a, SLICED, "sliced-none");
    a.cfg.split = (uint8_t)k->split;
    a.cfg.spawns = k->spawns;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    got = bridge_load(w->h.w, &a);
    (void)bridge_usage(w->h.w, &used, nullptr);
    shut += got != 0;
    whole += got && k->split == 1 && k->ranged;
    rules_need("workers: a load with no room for its slices", shut);
    rules_need("workers: a load with no room in its range", whole);
    if (want <= k->room ? !got && used.entities == want : got == 1
        && !used.entities && strstr(plan_heard.error, where))
        return (got || judge_reload(w, &a, want, t));
    return (kept_fail(t, "%u slices of %u spawns in %u ids%s: the load gave "
        "%d with %llu ids: %s", k->split, k->spawns, k->room, k->ranged
        ? " of a range" : "", got, (unsigned long long)used.entities,
        plan_heard.error));
}

static bool load_slices(plan_world_t *w, uint32_t split, uint32_t spawns)
{
    bridge_artifact_t a;

    host_state_guarded(&a, SLICED, "sliced-none");
    a.cfg.split = (uint8_t)split;
    a.cfg.spawns = spawns;
    return (!bridge_load(w->h.w, &a));
}

/*
** The world takes its own image again, from before the barrier that filled its
** slices, and the barrier fills them again in the same way.
*/
static bool judge_again(const plan_world_t *w, rules_try_t *t)
{
    rules_bytes_t b[3] = { rules_take(w->h.w, -1) };
    bool ok = b[0].len > 0;

    for (uint32_t i = 1; ok && i < 3; i++) {
        ok = !bridge_write(w->h.w, SLICED, nullptr, 0);
        b[i] = rules_take(w->h.w, -1);
        ok = ok && !bridge_apply_image(w->h.w, b[0].at, (uint64_t)b[0].len);
    }
    ok = ok ? rules_same(b[1], b[2], t, "a barrier that fills the slices again")
        : kept_fail(t, "no barrier: %s", plan_heard.error);
    for (uint32_t i = 0; i < 3; i++)
        free(b[i].at);
    return (ok);
}

/*
** The config of a module is not in its image. The image of a module with fewer
** spawns brings fewer ids, and the next barrier fills each slice up to its own
** spawns. The image of a module with more spawns has no room, and is refused.
*/
static bool judge_brought(rules_rng_t *r, rules_try_t *t)
{
    static const char REFUSED[] = "the image is refused: a module breaks a "
        "rule of the modules";
    workers_t k = { .split = 1 + rules_below(r, 4), .room = 200,
        .spawns = 1 + rules_below(r, 20), .ranged = rules_below(r, 2) };
    const uint32_t more = k.spawns + 1 + rules_below(r, 20);
    plan_world_t w[2] = {};
    bridge_budget_t used[2] = {};
    rules_bytes_t image = {};
    bool ok = open_world(&w[0], &k) && open_world(&w[1], &k)
        && load_slices(&w[0], k.split, k.spawns)
        && load_slices(&w[1], k.split, more);

    if (!ok)
        (void)kept_fail(t, "no slices: %s", plan_heard.error);
    image = ok ? rules_take(w[1].h.w, -1) : image;
    ok = ok && kept_give(&w[0], &w[1], t) && judge_again(&w[1], t);
    (void)bridge_usage(w[1].h.w, &used[0], nullptr);
    ok = ok && !bridge_write(w[1].h.w, SLICED, nullptr, 0);
    (void)bridge_usage(w[1].h.w, &used[1], nullptr);
    ok = ok && ((used[0].entities == k.split * k.spawns
        && used[1].entities == k.split * more) || kept_fail(t, "an image "
        "brings %llu ids to %u slices of %u spawns, and a barrier makes %llu "
        "of them", (unsigned long long)used[0].entities, k.split, more,
        (unsigned long long)used[1].entities));
    ok = ok && ((bridge_apply_image(w[0].h.w, image.at, (uint64_t)image.len)
        == 1 && plan_said(REFUSED)) || kept_fail(t, "an image with more ids "
        "than %u spawns is not refused: %s", k.spawns, plan_heard.error));
    free(image.at);
    plan_close(&w[1]);
    plan_close(&w[0]);
    return (ok);
}

/* Each entity that init or reload made has the type that it got there. */
static bool judge_made(plan_world_t *w, uint32_t made, uint32_t held,
    rules_try_t *t)
{
    const uint32_t type = plan_find_type(w->h.w, "pa:T0");
    bridge_budget_t used = {};
    uint32_t n = 0;
    uint64_t id;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (strcmp(plan_heard.r[i].text, "made"))
            continue;
        id = (uint64_t)plan_heard.r[i].arg[0] << 32 | plan_heard.r[i].arg[1];
        n += bridge_read_value(w->h.w, id, type, (bridge_buffer_t){}) == 1;
    }
    (void)bridge_usage(w->h.w, &used, nullptr);
    return ((n == made && used.entities == held) || kept_fail(t, "%u "
        "entities of an init have the type and the world holds %llu ids, not "
        "%u and %u: %s", n, (unsigned long long)used.entities, made, held,
        plan_heard.error));
}

/*
** A module with nothing to do is on no work list, and neither is a slice. Only a
** module that has a system whose lead changes stays there, with the count of
** these systems, and a slice has none of them. The image holds both:
** docs/intern/storage/storage_image_modules.c.md. The module has no change and
** no new id at that time.
*/
static bool judge_idle(plan_world_t *w, uint32_t split, uint32_t leads,
    rules_try_t *t)
{
    rules_bytes_t b = rules_take(w->h.w, -1);
    rules_read_t r = rules_open_section(b, WORKERS_SECTION);
    uint32_t v[4][2] = {};
    bool ok = true;

    for (uint32_t i = 0; ok && i < split; i++) {
        const uint32_t want = i ? 0 : leads;

        (void)rules_read_words(&r, v[0]);
        (void)rules_read(&r, 16);
        (void)rules_read_words(&r, v[1]);
        (void)rules_read(&r, 8ull * v[1][0]);
        (void)rules_read_words(&r, v[2]);
        ok = (!r.past && v[0][0] == (want != 0) && v[0][1] == want
            && !v[1][1] && !v[2][0]) || kept_fail(t, "slice %u of %u with "
            "nothing to do has the flags %u, %u systems with a lead and %u "
            "ids to hand out", i, split, v[0][0], v[0][1], v[1][1]);
    }
    free(b.at);
    return (ok);
}

/*
** The init of a module that splits spawns and attaches. That is of the
** module alone: each slice begins with all its spawns and with no change.
*/
static bool try_init(rules_rng_t *r, rules_try_t *t)
{
    static plan_world_t w;
    const uint32_t split = 2 + rules_below(r, 3);
    const uint32_t spawns = WORKERS_MADE + rules_below(r, 8);
    plan_module_t m = { .identity = "pa:one@0.1.0", .file = "planned",
        .split = (uint8_t)split, .guarded = true, .spawns = spawns };
    const uint32_t leads = rules_below(r, 2);
    uint32_t all = 0;
    bool ok;

    w = (plan_world_t){ .wide = true };
    ok = !plan_open(&w);
    for (uint32_t i = 0; ok && i < 2; i++) {
        const uint32_t made = 1 + rules_below(r, WORKERS_MADE);
        plan_t p = {};

        plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
        plan_add(&p, "k update %u 0.1.1 - -", (uint32_t)BRIDGE_RUN_SPLIT);
        for (uint32_t k = 1; k < 3; k++)
            plan_add(&p, "t 1 %u 4 4 pa:T%u { uint32_t v; }",
                (uint32_t)BRIDGE_SPARSE_SET, k);
        if (leads)
            plan_add(&p, "s update 1.1.%u,2.1.%u - -", (uint32_t)BRIDGE_AND,
                (uint32_t)BRIDGE_AND);
        for (uint32_t k = 1; k <= made; k++)
            plan_add(&p, "c 6 1 %u,0,0,0,%u,%u,0,5", (uint32_t)PLAYED_SPAWN,
                (uint32_t)PLAYED_ATTACH, k);
        m.reload = i != 0;
        plan_forget();
        ok = !plan_load(&w, &p, &m) && !bridge_run_phase(w.h.w, "update");
        all += made;
        ok = ok && judge_made(&w, made, all + split * spawns, t)
            && !bridge_run_phase(w.h.w, "update")
            && judge_idle(&w, split, leads, t);
    }
    if (!ok)
        (void)kept_fail(t, "no split module: %s", plan_heard.error);
    plan_close(&w);
    return (ok);
}

/*
** Each slice of a module gets the spawns that it states, or the load fails
** and tells why. So what a module gets does not depend on the room that
** other modules left: docs/extern/bridge.h.md, *The reservations*.
*/
bool rules_workers(rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0x1d8e4e27c47d124full };
    plan_world_t w;
    workers_t k;

    plan_room.leaves = true;
    for (uint32_t i = 0; i < 12 && !t->why[0]; i++) {
        w = (plan_world_t){};
        k = (workers_t){ .split = 1 + rules_below(&r, 4), .spawns = 2
            + rules_below(&r, 40), .ranged = i % 2, .place = i / 2 % 2 };
        k.room = k.split == 1 ? k.spawns - rules_below(&r, 2) : k.spawns
            + rules_below(&r, k.split * k.spawns);
        (void)((open_world(&w, &k) || kept_fail(t, "no world: %s",
            plan_heard.error)) && judge(&w, &k, t));
        plan_close(&w);
    }
    return (!t->why[0] && try_init(&r, t)
        && judge_brought(&r, t) && kept_rounds(&r, t));
}
