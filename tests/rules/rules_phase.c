/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_schedule.h"

static const char *const KINDS[2] = { "declared", "undeclared" };

/* A phase name: 1 of the 2 the host declares, or a name near one. */
static const char *pick_phase(rules_rng_t *r, uint32_t kind)
{
    static const char *const DECLARED[2] = { "update", "present" };
    static const char *const OTHER[6] = { "", "Update", "updat", "update ",
        "presents", "pre" };

    if (!kind)
        return (DECLARED[rules_below(r, 2)]);
    return (OTHER[rules_below(r, 6)]);
}

/* How many systems of the phase ran: sa and sb of update, sc and sd else. */
static uint32_t count_ran(bool update, uint32_t *others)
{
    const plan_record_t *k;
    uint32_t ran = 0;
    char last;

    *others = 0;
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        k = &plan_heard.r[i];
        if (strcmp(k->text, "ran"))
            continue;
        last = k->system[0] ? k->system[strlen(k->system) - 1] : 0;
        if ((last < 'c') == update)
            ran++;
        else
            (*others)++;
    }
    return (ran);
}

/* A declared phase runs its systems alone; another is refused, and runs none. */
static bool run_trial(plan_world_t *w, uint32_t kind, rules_try_t *t,
    rules_rng_t *r)
{
    const char *name = pick_phase(r, kind);
    bool lie = t->flag && !strcmp(t->flag, "lie");
    char want[64];
    int refused;
    uint32_t others;
    uint32_t ran;

    snprintf(want, sizeof(want), "phase '%s' is not one the deployment "
        "declared", name);
    plan_forget();
    refused = bridge_run_phase(w->h.w, name);
    ran = count_ran(!strcmp(name, "update"), &others);
    if ((kind || lie) && (!refused || !plan_said(want) || ran + others))
        snprintf(t->why, sizeof(t->why), "'%s': gave %d, ran %u systems and "
            "said '%s', and the rule refuses it and runs none", name,
            refused, ran + others, plan_heard.error);
    else if (!kind && (refused || ran != 2 || others))
        snprintf(t->why, sizeof(t->why), "'%s': gave %d and ran %u of its 2 "
            "systems and %u others", name, refused, ran, others);
    return (!t->why[0]);
}

/*
** bridge_run_phase runs a phase that the deployment declared, and refuses
** any other name: docs/extern/bridge.h.md, bridge_run_phase. The flag lie
** claims a refusal of each declared phase.
*/
bool rules_phase(rules_try_t *t)
{
    static plan_world_t w;
    rules_rng_t r = { t->seed ^ 0x9b05688c2b3e6c1full };
    uint32_t reached[2] = {};
    plan_t p = {};
    bool ok;

    w = (plan_world_t){};
    schedule_add_types(&p, "pa", 1);
    for (uint32_t i = 0; i < 4; i++)
        plan_add(&p, "s %s 0.1.1 - -", i < 2 ? "update" : "present");
    ok = schedule_open(&w, &p, t);
    for (uint32_t i = 0; ok && i < 8; i++) {
        ok = run_trial(&w, i % 2, t, &r);
        reached[i % 2] += ok;
    }
    plan_close(&w);
    printf("phase: seed %llu: reached %s %u, %s %u\n",
        (unsigned long long)t->seed, KINDS[0], reached[0], KINDS[1],
        reached[1]);
    return (ok && reached[0] && reached[1]);
}
