/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_schedule.h"

static const char *const GRANT[1] = { "pa:T0" };
static const char *const KINDS[3] = { "refused", "one-first", "two-first" };
static const char WANT[] = "'pa:one:sa' and 'pb:two:sa' both touch 'pa:T0' "
    "in phase 'update', one of them writing it, and no pair orders them";

typedef struct {
    uint32_t access[2];
    uint32_t pair;
    bridge_order_t order;
} order_trial_t;

/* Loads pb:two, which shares pa:T0 by a grant, with a system on it. */
static int load_two(plan_world_t *w, const order_trial_t *x)
{
    plan_t p = {};
    plan_module_t m = { .identity = "pb:two@0.1.0", .file = "planned-two",
        .grants = GRANT, .grant_count = 1 };

    schedule_add_types(&p, "pa", 1);
    plan_add(&p, "s update 0.%u.1 - -", x->access[1]);
    plan_forget();
    return (plan_load(w, &p, &m));
}

/*
** The systems pa:one:sa and pb:two:sa read or write pa:T0. A pair orders
** them, either way, or none does.
*/
static void make_trial(order_trial_t *x, rules_rng_t *r, uint32_t i)
{
    static const char *const NAMES[2] = { "pa:one:sa", "pb:two:sa" };

    x->access[0] = i < 3 ? 2 : 1 + rules_below(r, 2);
    x->access[1] = 1 + rules_below(r, 2);
    x->pair = i < 3 ? i : rules_below(r, 3);
    x->order = (bridge_order_t){ NAMES[x->pair == 2], NAMES[x->pair != 2] };
}

/* Judges trial x: gives the kind it reached, or -1. */
static int judge(plan_world_t *w, const order_trial_t *x)
{
    bool conflict = x->access[0] == 2 || x->access[1] == 2;
    int refused = load_two(w, x);
    uint32_t one;
    uint32_t two;

    if (conflict && !x->pair)
        return (refused && plan_said(WANT) ? 0 : -1);
    if (refused || bridge_run_phase(w->h.w, "update"))
        return (-1);
    one = schedule_place("pa:one@0.1.0", "sa");
    two = schedule_place("pb:two@0.1.0", "sa");
    if (!x->pair)
        return (one != UINT32_MAX && two != UINT32_MAX ? 1 + (one > two)
            : -1);
    if ((x->pair == 1) != (one < two) || one == UINT32_MAX)
        return (-1);
    return ((int)x->pair);
}

static bool run_trial(order_trial_t *x, uint32_t *reached, rules_try_t *t)
{
    static plan_world_t w;
    plan_t p = {};
    int kind = -1;

    w = (plan_world_t){ .order = &x->order, .order_count = x->pair != 0 };
    schedule_add_types(&p, "pa", 1);
    plan_add(&p, "s update 0.%u.1 - -", x->access[0]);
    if (schedule_open(&w, &p, t))
        kind = judge(&w, x);
    plan_close(&w);
    if (kind < 0 && !t->why[0])
        snprintf(t->why, sizeof(t->why), "access %u and %u, pair %u: said "
            "'%s', and the rule %s", x->access[0], x->access[1], x->pair,
            plan_heard.error, x->pair ? "runs the pair in its order"
            : "refuses a conflict that no pair orders");
    reached[kind < 0 ? 0 : kind] += kind >= 0;
    return (kind >= 0);
}

/*
** Two systems of two modules that conflict need a pair of the deployment,
** else the load of the second fails, and a pair orders them always:
** docs/extern/bridge_abi.h.md, Conflicts.
*/
bool rules_order(rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0x3c6ef372fe94f82bull };
    uint32_t reached[3] = {};
    order_trial_t x;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 9; i++) {
        make_trial(&x, &r, i);
        ok = run_trial(&x, reached, t);
    }
    printf("order: seed %llu: reached %s %u, %s %u, %s %u\n",
        (unsigned long long)t->seed, KINDS[0], reached[0], KINDS[1],
        reached[1], KINDS[2], reached[2]);
    return (ok && reached[0] && reached[1] && reached[2]);
}
