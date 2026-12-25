/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** The init of a module fails, so the world takes back the ids that it
** reserved for it. The ids before them end just under a multiple of 64, and
** these go beyond it. A peer that takes what changed is the same.
*/
constexpr uint32_t RETURNED_PAGE = 64;
constexpr uint32_t RETURNED_UNDER = 32;

static const char ME[] = "pa:one@0.1.0";
static const char OTHER[] = "pb:two@0.1.0";

static bool open_world(plan_world_t *w, uint32_t i, uint32_t spawns,
    rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = i ? "planned-two"
        : "planned", .spawns = spawns };
    const plan_t p = {};

    *w = (plan_world_t){ .wide = true };
    return ((!plan_open(w) && !plan_load(w, &p, &m))
        || kept_fail(t, "no world: %s", plan_heard.error));
}

bool rules_returned(rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0x629a292a367cd507ull };
    const uint32_t under = rules_below(&r, 4)
        ? rules_below(&r, RETURNED_UNDER) : 0;
    const uint32_t spawns = RETURNED_PAGE * (2 + rules_below(&r, 3)) - 1
        - under;
    const plan_module_t m = { .identity = OTHER, .file = "planned-three",
        .spawns = under + 1 + rules_below(&r, RETURNED_PAGE) };
    plan_world_t w[2] = {};
    plan_t p = {};
    int64_t since;
    bool ok;

    ok = open_world(&w[0], 0, spawns, t)
        && open_world(&w[1], 1, spawns, t)
        && kept_carry(&w[0], &w[1], -1, t);
    since = ok ? bridge_read_tick(w[0].h.w) : 0;
    plan_add(&p, "r 2 6 1");
    if (ok && !plan_load(&w[0], &p, &m))
        ok = kept_fail(t, "an init that fails is a load");
    ok = ok && !bridge_run_phase(w[0].h.w, "update")
        && kept_carry(&w[0], &w[1], since, t);
    for (uint32_t i = 0; i < 2; i++)
        plan_close(&w[i]);
    return (ok);
}
