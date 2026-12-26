/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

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

/* Another module has a range too, before or after that of the slices. */
static bool open_world(plan_world_t *w, workers_t *k)
{
    plan_forget();
    host_init(&w->h, 0, nullptr);
    w->h.cfg.backend_count = 1;
    k->ranges[k->place] = (bridge_range_t){ "sliced:sliced", 8, k->room };
    k->ranges[!k->place] = (bridge_range_t){ "pb:other", 200, 4 };
    w->h.cfg.ranges = k->ranged ? k->ranges : nullptr;
    w->h.cfg.range_count = k->ranged ? 2 : 0;
    if (!k->ranged)
        w->h.cfg.budget.entities = k->room + 1;
    w->h.w = bridge_create(&w->h.cfg, plan_hear, nullptr);
    return (w->h.w != nullptr);
}

/*
** A reload does not refuse for want of ids, as the old slices hold theirs
** until the new ones take over. The next barrier fills each slice.
*/
static bool judge_reload(plan_world_t *w, const bridge_artifact_t *a,
    uint32_t want, rules_try_t *t)
{
    bridge_budget_t used = {};
    const int got = bridge_reload(w->h.w, a, 1);

    if (!got)
        (void)bridge_run_phase(w->h.w, "update");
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
    host_state_guarded(&a, "sliced:sliced@0.1.0", "sliced-none");
    a.cfg.split = (uint8_t)k->split;
    a.cfg.spawns = k->spawns;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    got = bridge_load(w->h.w, &a);
    (void)bridge_usage(w->h.w, &used, nullptr);
    if (want <= k->room ? !got && used.entities == want : got == 1
        && !used.entities && strstr(plan_heard.error, where)) {
        shut += got != 0;
        whole += got && k->split == 1 && k->ranged;
        rules_need("workers: a load with no room for its slices", shut);
        rules_need("workers: a load with no room in its range", whole);
        return (got || judge_reload(w, &a, want, t));
    }
    return (kept_fail(t, "%u slices of %u spawns in %u ids%s: the load gave "
        "%d with %llu ids: %s", k->split, k->spawns, k->room, k->ranged
        ? " of a range" : "", got, (unsigned long long)used.entities,
        plan_heard.error));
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
    return (!t->why[0]);
}
