/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_schedule.h"

constexpr uint32_t OWN_SYSTEMS = 3;

typedef struct {
    uint32_t access[OWN_SYSTEMS];
    uint8_t before[OWN_SYSTEMS];
    uint8_t reach[OWN_SYSTEMS];
    bool loose;
} own_trial_t;

static void write_before(uint8_t mask, char *out, size_t room)
{
    int used = 0;

    snprintf(out, room, "-");
    for (uint32_t j = 0; j < OWN_SYSTEMS; j++)
        if (mask >> j & 1)
            used += snprintf(out + used, room - (size_t)used, "%s%u",
                used ? "," : "", j);
}

/*
** System i reads or writes T0, and states a random part of the earlier
** ones. In trial 0 they state each of them, and in trial 1 none, with a
** write in each. Trial x is loose when 2 systems that conflict have no chain
** of before between them.
*/
static void plan_systems(own_trial_t *x, plan_t *p, rules_rng_t *r,
    uint32_t trial)
{
    char list[16];
    bool conflict;

    x->loose = false;
    for (uint32_t i = 0; i < OWN_SYSTEMS; i++) {
        x->access[i] = trial == 1 ? 2 : 1 + rules_below(r, 2);
        x->before[i] = (uint8_t)(rules_below(r, 1u << i));
        if (trial < 2)
            x->before[i] = (uint8_t)(trial ? 0 : (1u << i) - 1u);
        x->reach[i] = x->before[i];
        for (uint32_t j = 0; j < i; j++)
            x->reach[i] |= x->before[i] >> j & 1 ? x->reach[j] : 0;
        for (uint32_t j = 0; j < i; j++) {
            conflict = x->access[i] == 2 || x->access[j] == 2;
            x->loose = x->loose || (conflict && !(x->reach[i] >> j & 1));
        }
        write_before(x->before[i], list, sizeof(list));
        plan_add(p, "s update 0.%u.1 %s -", x->access[i], list);
    }
}

/* Each system runs after each system that its chain of before names. */
static bool is_in_order(const own_trial_t *x)
{
    char name[3] = "sa";
    uint32_t place[OWN_SYSTEMS];
    bool ok = true;

    for (uint32_t i = 0; i < OWN_SYSTEMS; i++) {
        name[1] = (char)('a' + i);
        place[i] = schedule_place("pa:one@0.1.0", name);
        ok = ok && place[i] != UINT32_MAX;
    }
    for (uint32_t i = 0; i < OWN_SYSTEMS; i++)
        for (uint32_t j = 0; j < i; j++)
            ok = ok && (!(x->reach[i] >> j & 1) || place[j] < place[i]);
    return (ok);
}

static bool run_trial(rules_rng_t *r, uint32_t trial, uint32_t *reached,
    rules_try_t *t)
{
    static plan_world_t w;
    own_trial_t x;
    plan_t p = {};
    plan_module_t m = { .identity = "pa:one@0.1.0", .file = "planned" };
    bool ok;

    w = (plan_world_t){};
    schedule_add_types(&p, "pa", 1);
    plan_systems(&x, &p, r, trial);
    ok = !plan_open(&w);
    if (x.loose)
        ok = ok && plan_load(&w, &p, &m) && plan_said("and their module "
            "states no order of them");
    else
        ok = ok && !plan_load(&w, &p, &m) && !bridge_run_phase(w.h.w,
            "update") && is_in_order(&x);
    plan_close(&w);
    if (!ok)
        snprintf(t->why, sizeof(t->why), "access %u %u %u, before %u %u %u: "
            "said '%s', and the rule %s", x.access[0], x.access[1],
            x.access[2], x.before[0], x.before[1], x.before[2],
            plan_heard.error, x.loose ? "refuses it" : "runs it in order");
    reached[x.loose] += ok;
    return (ok);
}

/*
** Two systems of one module that conflict need an order that the module
** states in before, or a chain of them, else the load fails. Before always
** holds: docs/extern/bridge_abi.h.md, Conflicts.
*/
bool rules_own(rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0xa54ff53a5f1d36f1ull };
    uint32_t reached[2] = {};
    bool ok = true;

    for (uint32_t i = 0; ok && i < 8; i++)
        ok = run_trial(&r, i, reached, t);
    printf("own: seed %llu: reached in-order %u, refused %u\n",
        (unsigned long long)t->seed, reached[0], reached[1]);
    return (ok && reached[0] && reached[1]);
}
