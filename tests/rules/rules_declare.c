/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_declare.h"

/* The types of trial x as statements: pl:E, pl:B, pl:N, then pl:C. */
void declare_plan(const declare_trial_t *x, plan_t *p)
{
    char text[PLAN_LINE];
    declare_laid_t n;

    declare_lay(x, &x->n, &n);
    declare_write_consts(&x->e, text, sizeof(text));
    plan_add(p, "t 2 1 %u %u pl:E%u %s", x->e.size, x->e.size, x->id, text);
    declare_write_consts(&x->b, text, sizeof(text));
    plan_add(p, "t 3 1 %u %u pl:B%u %s", x->b.size, x->b.size, x->id, text);
    declare_write_struct(x, &x->n, text, sizeof(text));
    plan_add(p, "t 1 1 %u %u pl:N%u %s", n.size, n.align, x->id, text);
    declare_write_struct(x, &x->c, text, sizeof(text));
    plan_add(p, "t 1 1 %u %u pl:C%u %s", x->size, x->align, x->id, text);
}

/*
** Loads the module of trial x: a fault refuses it with the text of the fault,
** and a valid one loads with each type described as the rule lays it out.
*/
static bool run_trial(plan_world_t *w, const declare_trial_t *x,
    rules_try_t *t)
{
    plan_t p = {};
    char identity[32];
    plan_module_t m = { .identity = identity, .file = "planned" };
    int refused;

    snprintf(identity, sizeof(identity), "pl:d%u@0.1.0", x->id);
    declare_plan(x, &p);
    plan_forget();
    refused = plan_load(w, &p, &m);
    if (x->refusal[0] && (!refused || !plan_said(x->refusal)))
        snprintf(t->why, sizeof(t->why), "%s: the load gave %d and said "
            "'%s', and the rule refuses it with '%s'",
            DECLARE_FAULT_NAMES[x->fault], refused, plan_heard.error,
            x->refusal);
    else if (!x->refusal[0] && refused)
        snprintf(t->why, sizeof(t->why), "valid: the load was refused: %s",
            plan_heard.error);
    else if (!x->refusal[0] && declare_check(w, x, t))
        (void)bridge_unload(w->h.w, identity);
    return (!t->why[0]);
}

static bool say_reach(const rules_try_t *t, const uint32_t *reached)
{
    bool all = true;

    printf("declare: seed %llu: reached", (unsigned long long)t->seed);
    for (uint32_t k = 0; k < DECLARE_FAULTS; k++) {
        printf(" %s %u", DECLARE_FAULT_NAMES[k], reached[k]);
        all = all && reached[k];
    }
    printf("\n");
    return (all);
}

/*
** Each declaration with 1 fault of the table is refused with the text of the
** fault, and each valid one loads, laid out as C lays it out, with its
** constants: docs/extern/bridge_schema.h.md. The flag lie claims a refusal
** of each valid one.
*/
bool rules_declare(rules_try_t *t)
{
    static declare_trial_t x;
    static plan_world_t w;
    rules_rng_t r = { t->seed ^ 0xd1b54a32d192ed03ull };
    uint32_t reached[DECLARE_FAULTS] = {};
    bool ok;

    w = (plan_world_t){ .wide = true };
    ok = !plan_open(&w);
    for (uint32_t i = 0; ok && i < 2 * DECLARE_FAULTS; i++) {
        x.id = i;
        x.fault = i % DECLARE_FAULTS;
        x.turn = (uint32_t)t->seed * 2 + i / DECLARE_FAULTS;
        declare_make(&x, &r);
        declare_spoil(&x);
        if (!x.fault && t->flag && !strcmp(t->flag, "lie"))
            snprintf(x.refusal, sizeof(x.refusal), "a lie");
        ok = run_trial(&w, &x, t);
        reached[x.fault] += ok;
    }
    plan_close(&w);
    return (say_reach(t, reached) && ok);
}
