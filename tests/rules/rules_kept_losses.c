/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

static const char *const LOSS[1] = { "game:Gone" };

static bool try_count(plan_world_t *w, int64_t losses, rules_try_t *t)
{
    bridge_artifact_t a;
    char want[96];
    int got;

    host_state_plain(&a, "game:fp@0.1.0", nullptr);
    host_name_module(&a, "fp");
    a.cfg.losses = LOSS;
    a.cfg.loss_count = losses;
    snprintf(want, sizeof(want), "it states %lld losses, which is more than",
        (long long)losses);
    plan_forget();
    got = bridge_load(w->h.w, &a);
    if (got == 1 && strstr(plan_heard.error, want)
        && !bridge_list_modules(w->h.w, nullptr, 0)) {
        printf("losses: %s\n", plan_heard.error);
        return (true);
    }
    return (kept_fail(t, "the load gave %d for %lld losses: %s", got,
        (long long)losses, plan_heard.error));
}

/*
** Bridge keeps a count of losses as it is stated, or refuses the module with
** that count. Its 32 low bits, which are often 0 or 1 here, are never taken
** for the count.
*/
bool rules_losses(rules_try_t *t)
{
    static plan_world_t w;
    rules_rng_t r = { t->seed ^ 0x589965cc75374cc3ull };
    uint64_t high;
    bool ok;

    w = (plan_world_t){};
    ok = !plan_open(&w) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < 16; i++) {
        high = 1ull << rules_below(&r, 31);
        ok = try_count(&w, (int64_t)(high << 32 | rules_below(&r, 2)), t);
    }
    plan_close(&w);
    return (ok);
}
