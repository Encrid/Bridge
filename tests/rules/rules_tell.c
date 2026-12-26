/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_schedule.h"

static const char *const TERMS[3] = { "0.1.1", "0.1.1,1.1.1", "0.1.1,1.1.2" };
static const char *const KINDS[TELL_KINDS] = { "enter", "attach-alone",
    "leave", "removed-value" };

static bool open_world(plan_world_t *w, tell_world_t *s, rules_try_t *t)
{
    plan_t p = {};

    *s = (tell_world_t){ .terms = t->seed % 3 };
    schedule_add_types(&p, "pa", 2);
    plan_add(&p, "o 7 %s - - -", TERMS[s->terms]);
    if (!schedule_open(w, &p, t))
        return (false);
    for (uint32_t e = 0; e < TELL_ENTITIES; e++)
        s->alive[e] = true;
    return (!bridge_spawn(w->h.w, "pa:one@0.1.0", s->ids, TELL_ENTITIES));
}

/* Applies the edits of step in the model, then in 1 write of the host. */
static bool write_step(plan_world_t *w, tell_world_t *s, uint32_t step,
    rules_rng_t *r)
{
    tell_edit_t x[TELL_ENTITIES];
    bridge_edit_t edits[TELL_ENTITIES];
    uint32_t types[2] = { plan_find_type(w->h.w, "pa:T0"),
        plan_find_type(w->h.w, "pa:T1") };
    uint32_t n = tell_make_step(s, step, x, r);
    int got;

    tell_begin(s);
    for (uint32_t i = 0; i < n; i++) {
        tell_apply(s, &x[i]);
        edits[i] = (bridge_edit_t){ x[i].kind, types[x[i].type],
            s->ids[x[i].e], &x[i].value };
    }
    plan_forget();
    got = bridge_write(w->h.w, "pa:one@0.1.0", edits, n);
    return (got == 0 || got == BRIDGE_WRITE_SKIPPED);
}

/* The observer is off in the steps 9 to 11, and it hears nothing then. */
static bool turn(plan_world_t *w, tell_world_t *s, uint32_t step)
{
    s->off = step >= 9 && step < 12;
    return (bridge_set_system(w->h.w, 0, !s->off));
}

/* The told events of entity e, and its removed value, as records say. */
static uint32_t read_told(const tell_world_t *s, uint32_t e, uint32_t *value,
    uint32_t *times)
{
    const plan_record_t *k;
    uint32_t events = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        k = &plan_heard.r[i];
        if (!strcmp(k->text, "told a") && k->arg[1] == (uint32_t)s->ids[e]) {
            events |= k->arg[0];
            (*times)++;
        }
        if (!strcmp(k->text, "removed a") && i && plan_heard.r[i - 1].arg[1]
            == (uint32_t)s->ids[e])
            *value = k->arg[0] & 1 ? k->arg[1] : 0;
    }
    return (events);
}

/* Each entity is told once, of the events of the rule, with its value. */
static bool judge(tell_world_t *s, rules_try_t *t, uint32_t step)
{
    uint32_t value;
    uint32_t times;
    uint32_t got;
    uint32_t want;

    for (uint32_t e = 0; e < TELL_ENTITIES && !t->why[0]; e++) {
        value = 0;
        times = 0;
        got = read_told(s, e, &value, &times);
        want = s->off ? 0 : tell_get_owed(s, e);
        if (got != want || times != (want != 0) || (want
            & BRIDGE_ON_LEAVE && value != s->held[e][0]))
            snprintf(t->why, sizeof(t->why), "step %u, entity %u: told %u "
                "times of %u with %u, and the rule tells %u with %u", step, e,
                times, got, value, want, s->held[e][0]);
        s->reached[0] += (want & BRIDGE_ON_ENTER) != 0;
        s->reached[1] += want == BRIDGE_ON_ATTACH;
        s->reached[2] += (want & BRIDGE_ON_LEAVE) != 0;
        s->reached[3] += want == BRIDGE_ON_LEAVE && value;
    }
    return (!t->why[0]);
}

/*
** An observer of Enter, Attach and Leave hears each entity that a write of
** the host made enter its terms, get an attach of a term, or leave them,
** once, with the value that a leave removed: docs/extern/bridge_abi.h.md,
** observe. The terms are random among 3 sets. An event that comes while the
** observer is off is lost.
*/
bool rules_tell(rules_try_t *t)
{
    static plan_world_t w;
    static tell_world_t s;
    rules_rng_t r = { t->seed ^ 0xbf58476d1ce4e5b9ull };
    bool ok;
    bool all = true;

    w = (plan_world_t){};
    ok = open_world(&w, &s, t);
    for (uint32_t step = 0; ok && step < 15; step++)
        ok = !turn(&w, &s, step) && write_step(&w, &s, step, &r) && judge(&s, t, step);
    plan_close(&w);
    printf("tell: seed %llu: terms %s: reached", (unsigned long long)t->seed,
        TERMS[s.terms]);
    for (uint32_t k = 0; k < TELL_KINDS; k++) {
        printf(" %s %u", KINDS[k], s.reached[k]);
        all = all && s.reached[k];
    }
    printf("\n");
    return (ok && all);
}
