/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_schedule.h"

constexpr uint32_t CALLED_KINDS = 5;

static const char *const KINDS[CALLED_KINDS] = { "clean", "failed", "ended",
    "asked-again", "destroyed-its-rows" };

typedef struct {
    uint32_t rows;
    uint32_t drops;
    uint32_t answer;
} called_trial_t;

static bool open_trial(plan_world_t *w, const called_trial_t *x)
{
    plan_t p = {};
    plan_module_t m = { .identity = "pa:one@0.1.0", .file = "planned" };
    uint64_t ids[TELL_ENTITIES];

    *w = (plan_world_t){};
    schedule_add_types(&p, "pa", 1);
    plan_add(&p, "x update 0 %u %u", x->drops, x->answer);
    return (!plan_open(w) && !plan_load(w, &p, &m)
        && !bridge_spawn(w->h.w, m.identity, ids, TELL_ENTITIES)
        && (!x->rows || schedule_attach(w, ids, x->rows, 0)));
}

/*
** The phase gives 2 for an end and 3 for a system that asks again, and a
** failure is said 1 time. A system with no row is not called.
*/
static bool judge(const called_trial_t *x, int got, rules_try_t *t)
{
    const uint32_t answer = x->rows ? x->answer : 0;
    const int want = answer > 1 ? (int)answer : 0;
    uint32_t ran = plan_count_said("ran", "pa:one");
    bool failed = plan_said("answered 3");

    if (ran == (x->rows != 0) && got == want && failed == (answer == 1))
        return (true);
    snprintf(t->why, sizeof(t->why), "%u rows, destroyed %u, answer %u: ran "
        "%u times, the phase gave %d and a failure was said %d times, and "
        "the rule says %d, %d and %d", x->rows, x->drops, x->answer, ran, got,
        failed, x->rows != 0, want, answer == 1);
    return (false);
}

static bool run_trial(const called_trial_t *x, uint32_t *reached,
    rules_try_t *t)
{
    static plan_world_t w;
    bool ok = open_trial(&w, x);
    int got = -1;

    if (ok) {
        plan_forget();
        got = bridge_run_phase(w.h.w, "update");
        ok = judge(x, got, t);
    } else {
        snprintf(t->why, sizeof(t->why), "no world: %s", plan_heard.error);
    }
    plan_close(&w);
    reached[x->answer] += x->rows != 0;
    reached[4] += x->rows && x->drops;
    return (ok);
}

/*
** The answer of each call counts, also when the call left its system with no
** row: docs/extern/bridge_abi.h.md, BRIDGE_END and BRIDGE_AGAIN. An exclusive
** system that Bridge skips with no row destroys its rows in its call, or
** keeps them, and gives each answer.
*/
bool rules_called(rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0x510e527fade682d1ull };
    uint32_t reached[CALLED_KINDS] = {};
    called_trial_t x;
    bool ok = true;
    bool all = true;

    for (uint32_t i = 0; ok && i < 10; i++) {
        x = (called_trial_t){ 1 + rules_below(&r, TELL_ENTITIES), i / 4 % 2,
            i % 4 };
        if (i >= 8)
            x = (called_trial_t){ 0, rules_below(&r, 2), rules_below(&r, 4) };
        ok = run_trial(&x, reached, t);
    }
    printf("called: seed %llu: reached", (unsigned long long)t->seed);
    for (uint32_t k = 0; k < CALLED_KINDS; k++) {
        printf(" %s %u", KINDS[k], reached[k]);
        all = all && reached[k];
    }
    printf("\n");
    return (ok && all);
}
