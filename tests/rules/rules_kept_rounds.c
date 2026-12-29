/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "cut.h"
#include "rules_kept.h"
#include "rules_kept_exact.h"

/*
** A split module goes and comes again. From the second round on, the world has the
** same memory after each round, so no count of its slices stays. Only the test build counts the bytes
** of its blocks.
*/
constexpr uint32_t ROUNDS = 4;

static bool go_round(plan_world_t *w, const plan_t *p, const plan_module_t *m)
{
    return (!plan_load(w, p, m) && !bridge_run_phase(w->h.w, "update")
        && !bridge_unload(w->h.w, m->identity)
        && !bridge_run_phase(w->h.w, "update"));
}

bool kept_rounds(rules_rng_t *r, rules_try_t *t)
{
    static plan_world_t w;
    const plan_module_t one = { .identity = "pa:one@0.1.0",
        .file = "planned", .split = (uint8_t)(2 + rules_below(r, 4)),
        .spawns = 1 + rules_below(r, 8) };
    int64_t first = 0;
    int64_t now;
    plan_t p = {};
    bool ok;

    w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 1 4 4 pa:N { uint32_t v; }");
    plan_add(&p, "k update %u 0.1.%u - 0", (uint32_t)BRIDGE_RUN_SPLIT,
        (uint32_t)BRIDGE_AND);
    ok = !plan_open(&w);
    for (uint32_t i = 0; ok && i < ROUNDS; i++) {
        ok = go_round(&w, &p, &one) || kept_fail(t, "round %u: %s", i,
            plan_heard.error);
        now = cut_heap();
        first = i > 1 ? first : now;
        ok = ok && (now == first || kept_fail(t, "the blocks of the world have "
            "%lld bytes after round 1 and %lld after round %u",
            (long long)first, (long long)now, i));
    }
    plan_close(&w);
    return (ok);
}
