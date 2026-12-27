/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** A host takes more ids than the block of a module has, so Bridge fills the
** block again before the next barrier. A reload can state fewer spawns, and
** then the block gives ids back. A delta since an image of the same tick gives
** the peer the same block as an image: docs/extern/bridge.h.md,
** *bridge_take_delta*.
*/
constexpr uint32_t REFILLED_TURNS = 16;
constexpr uint32_t REFILLED_SPAWNS = 24;

static const char ME[] = "pa:one@0.1.0";

static bool load(plan_world_t *w, uint32_t spawns, bool reload)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .guarded = true, .spawns = spawns, .reload = reload };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:T { uint32_t v; }");
    plan_add(&p, "s update 0.1.1 - -");
    return (!plan_load(w, &p, &m));
}

/* Takes some ids 2 times: a few, or so many that the second time fills it. */
static bool take_ids(plan_world_t *w, uint32_t spawns, rules_rng_t *r)
{
    const uint32_t most = rules_below(r, 2) ? spawns : (spawns + 3) / 4;
    uint64_t ids[REFILLED_SPAWNS];
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++)
        ok = !bridge_spawn(w->h.w, ME, ids, 1 + rules_below(r, most));
    return (ok);
}

static bool step(plan_world_t *w, plan_world_t *peer, uint32_t *spawns,
    rules_rng_t *r, rules_try_t *t)
{
    int64_t since;

    if (!take_ids(w, *spawns, r))
        return (kept_fail(t, "no spawn: %s", plan_heard.error));
    since = bridge_read_tick(w->h.w);
    if (!kept_carry(w, peer, -1, t))
        return (false);
    if (rules_below(r, 2)) {
        *spawns = 1 + rules_below(r, REFILLED_SPAWNS);
        if (!load(w, *spawns, true))
            return (kept_fail(t, "no reload: %s", plan_heard.error));
    }
    if ((rules_below(r, 2) && !take_ids(w, *spawns, r))
        || bridge_run_phase(w->h.w, "update"))
        return (kept_fail(t, "no phase: %s", plan_heard.error));
    return (kept_carry(w, peer, since, t));
}

bool rules_kept_refilled(rules_rng_t *r, rules_try_t *t)
{
    plan_world_t w[2] = { { .wide = true }, { .wide = true } };
    uint32_t spawns = REFILLED_SPAWNS;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++)
        ok = (!plan_open(&w[i]) && load(&w[i], spawns, false))
            || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < REFILLED_TURNS; i++)
        ok = step(&w[0], &w[1], &spawns, r, t);
    plan_close(&w[0]);
    plan_close(&w[1]);
    return (ok);
}
