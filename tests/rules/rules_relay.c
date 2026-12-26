/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_relay.h"

/* The types of t as statements of the plan: pl:E, pl:N, pl:C, pl:T, pl:L. */
void relay_plan(const relay_types_t *t, plan_t *p)
{
    char text[PLAN_LINE];
    relay_laid_t n;
    relay_laid_t c;

    relay_lay(t, &t->n, &n);
    relay_lay(t, &t->c, &c);
    relay_write_enum(&t->e, text, sizeof(text));
    plan_add(p, "t %u 1 %u %u pl:E %s", BRIDGE_ENUM
        + t->e.bits, RELAY_PRIMS[t->e.base].size,
        RELAY_PRIMS[t->e.base].size, text);
    relay_write_struct(&t->n, text, sizeof(text));
    plan_add(p, "t 1 1 %u %u pl:N %s", n.size, n.align, text);
    relay_write_struct(&t->c, text, sizeof(text));
    plan_add(p, "t 1 1 %u %u pl:C %s", c.size, c.align, text);
    plan_add(p, "t 4 1 0 1 pl:T ");
    relay_lay_list(t, &c);
    relay_write_list(&t->l, text, sizeof(text));
    plan_add(p, "t 1 1 %u %u pl:L %s", c.size, c.align, text);
}

static bool open_world(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    rules_rng_t *r)
{
    plan_t p = {};
    plan_module_t m = { .identity = "pl:relay@0.1.0", .file = "planned" };

    relay_make(&x->now, r);
    relay_plan(&x->now, &p);
    *w = (plan_world_t){};
    if (!plan_open(w) && !plan_load(w, &p, &m))
        return (true);
    snprintf(t->why, sizeof(t->why), "no world: %s", plan_heard.error);
    return (false);
}

/* No room for the losses, 1 byte too few, exactly enough, or more. */
static uint32_t draw_lost_room(const relay_trial_t *x, rules_rng_t *r)
{
    const uint32_t len = (uint32_t)strlen(x->lost);
    const uint32_t rooms[4] = { 0, len, len + 1, RELAY_TEXT };

    return (rooms[rules_below(r, 4)]);
}

/*
** Runs 3 trials of each kind. The flag lie claims a refusal of each gained
** constant, so that the rule must fail.
*/
static bool run_trials(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    uint32_t *reached)
{
    rules_rng_t r = { t->seed ^ 0x2545f4914f6cdd1dull };
    bool lie = t->flag && !strcmp(t->flag, "lie");
    bool ok = true;

    for (uint32_t i = 0; ok && i < 3 * RELAY_KINDS; i++) {
        x->kind = i % RELAY_KINDS;
        relay_spoil(x, &r);
        for (uint32_t k = 0; k < RELAY_ROOM; k++)
            x->in[k] = (uint8_t)(1 + rules_below(&r, 255));
        if (x->on_list)
            memcpy(x->in, &x->head, sizeof(x->head));
        relay_expect(x);
        if (lie && !x->kind)
            snprintf(x->refusal, RELAY_TEXT, "a lie");
        x->lost_room = draw_lost_room(x, &r);
        ok = relay_try(w, x, t) && relay_try_bent(w, x, t, &r);
        reached[x->kind] += ok;
    }
    return (ok);
}

/* Prints the trials of each kind that passed, and fails at a kind of none. */
static bool say_reach(const rules_try_t *t, const uint32_t *reached)
{
    bool all = true;

    printf("relay: seed %llu: reached", (unsigned long long)t->seed);
    for (uint32_t k = 0; k < RELAY_KINDS; k++) {
        printf(" %s %u", RELAY_KIND_NAMES[k], reached[k]);
        all = all && reached[k];
    }
    printf("\n");
    return (all);
}

/*
** bridge_relay carries each value of an old layout by the rule of
** docs/extern/bridge.h.md, bridge_relay, and docs/extern/bridge_schema.h.md:
** a refusal with its text, or the bytes and the losses that the rule gives.
** The work grows as the save does.
*/
bool rules_relay(rules_try_t *t)
{
    static relay_trial_t x;
    static plan_world_t w;
    rules_rng_t r = { t->seed ^ 0x9e3779b97f4a7c15ull };
    uint32_t reached[RELAY_KINDS] = {};
    bool ok = open_world(&w, &x, t, &r) && run_trials(&w, &x, t, reached)
        && relay_try_large(&w, &x, t, &r)
        && relay_try_frozen(t->seed % 2, t);

    plan_close(&w);
    if (!say_reach(t, reached) && ok)
        snprintf(t->why, sizeof(t->why), "a kind of trial was not reached");
    return (ok && !t->why[0]);
}
