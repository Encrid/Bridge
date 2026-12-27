/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_schedule.h"

/*
** What a group leaves behind it. A refused one keeps each module as it was, so
** another module cannot give a type of them another layout. A good one tells
** each field that it accepts to lose. The next group can give the field again.
**
** The first module declares pa:Out, which has a field of its type, and the
** second one finds it. pc:three is loaded before the 2, and runs after the
** first one by a pair of the deployment.
*/
constexpr uint32_t GROUPED = 2;

enum grouped_step { GROUPED_FIRST, GROUPED_BAD, GROUPED_LEFT, GROUPED_LESS,
    GROUPED_MORE };

static const char *const IDENTITIES[GROUPED] = { "pa:one@0.1.0",
    "pb:two@0.1.0" };
static const char *const FILES[GROUPED] = { "planned", "planned-two" };
static const char *const NAMES[GROUPED] = { "pa:T0", "pb:T0" };
static const char *const GRANTS[2] = { "pa:Out", "pa:Pos" };
static const char *const LOST[GROUPED] = { "pa:T0.b", "pb:T0.b" };

static const bridge_order_t PAIR = { "pa:one:sa", "pc:three:sa" };

typedef struct {
    plan_world_t w;
    plan_t p[GROUPED];
    plan_stated_t made[GROUPED];
    uint32_t bad;
    uint64_t id;
} grouped_t;

/*
** The module bad of the first refused group states its type 2 ways. The first
** module of the second one gives its type a field more, and has no pa:Out and
** no system. That group is refused at its end, after the systems of each new
** version are in order.
*/
static plan_module_t state(grouped_t *s, uint32_t i, enum grouped_step step)
{
    plan_t *p = &s->p[i];

    *p = (plan_t){};
    if (step == GROUPED_LEFT && !i)
        plan_add(p, "t 1 1 12 4 pa:T0 { uint32_t a; uint32_t b; uint32_t c; "
            "}");
    else
        plan_add(p, step == GROUPED_LESS ? "t 1 1 4 4 %s { uint32_t a; }"
            : "t 1 1 8 4 %s { uint32_t a; uint32_t b; }", NAMES[i]);
    if (i)
        plan_add(p, "f pa:Out 0");
    else if (step != GROUPED_LEFT)
        plan_add(p, "t 1 1 %u 4 pa:Out { T0 v; }", step == GROUPED_LESS ? 4
            : 8);
    if (step == GROUPED_BAD && i == s->bad)
        plan_add(p, "t 1 1 4 4 %s { uint32_t c; }", NAMES[i]);
    if (step == GROUPED_MORE)
        plan_add(p, i ? "h 1 1 1" : "t 1 1 4 4 pa:Pos { uint32_t v; }");
    if (i || step != GROUPED_LEFT)
        plan_add(p, "s update 0.1.1 - -");
    plan_add(p, "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_ENTER);
    return ((plan_module_t){ .identity = IDENTITIES[i], .file = FILES[i],
        .guarded = true, .reload = step != GROUPED_FIRST,
        .grants = GRANTS, .grant_count = 2 * i, .losses = &LOST[i],
        .loss_count = step == GROUPED_LESS });
}

static int reload_both(grouped_t *s, enum grouped_step step)
{
    bridge_artifact_t a[GROUPED];
    plan_module_t m;

    for (uint32_t i = 0; i < GROUPED; i++) {
        m = state(s, i, step);
        plan_state(&s->made[i], &s->w, &s->p[i], &m);
        a[i] = s->made[i].a;
    }
    plan_forget();
    return (bridge_reload(s->w.h.w, a, GROUPED));
}

/* The entity has both types, with 7 and 9. */
static bool open_world(grouped_t *s)
{
    static const uint32_t VALUE[2] = { 7, 9 };
    const plan_module_t after = { .identity = "pc:three@0.1.0",
        .file = "planned-three" };
    plan_t p = {};
    bool ok;

    plan_add(&p, "s update - - -");
    s->w = (plan_world_t){ .order = &PAIR, .order_count = 1 };
    ok = !plan_open(&s->w) && !plan_load(&s->w, &p, &after);
    for (uint32_t i = 0; ok && i < GROUPED; i++) {
        const plan_module_t m = state(s, i, GROUPED_FIRST);

        ok = !plan_load(&s->w, &s->p[i], &m);
    }
    ok = ok && !bridge_spawn(s->w.h.w, IDENTITIES[0], &s->id, 1);
    for (uint32_t i = 0; ok && i < GROUPED; i++) {
        const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
            NAMES[i]), s->id, VALUE };

        ok = !bridge_write(s->w.h.w, IDENTITIES[i], &e, 1);
    }
    return (ok);
}

/* A group says 1 time which field of module i it loses. */
static bool told(uint32_t i, rules_try_t *t)
{
    char text[PLAN_LINE];
    uint32_t n = 0;

    (void)snprintf(text, sizeof(text), "module '%s' is reloaded, and '%s' is "
        "lost from 2 rows, as it accepted", IDENTITIES[i], LOST[i]);
    for (uint32_t k = 0; k < plan_heard.count && k < PLAN_HEARD; k++)
        n += !strcmp(plan_heard.r[k].text, text);
    return (n == 1 || kept_fail(t, "%u records tell that a group loses '%s'",
        n, LOST[i]));
}

/* Each type has the bytes of len, and the entity its values. */
static bool judge(const grouped_t *s, uint32_t len, uint32_t b, rules_try_t *t)
{
    uint32_t got[2] = {};
    int is;

    for (uint32_t i = 0; i < GROUPED; i++) {
        got[1] = 0;
        is = bridge_read_value(s->w.h.w, s->id, plan_find_type(s->w.h.w,
            NAMES[i]), (bridge_buffer_t){ got, len });
        if (is != 1 || got[0] != 7 || got[1] != b)
            return (kept_fail(t, "after a group, '%s' of %u bytes reads %d "
                "with %u and %u", NAMES[i], len, is, got[0], got[1]));
    }
    return (true);
}

/* Another module cannot change a type that a module of the group declares. */
static bool try_other(grouped_t *s, uint32_t i, rules_try_t *t)
{
    const plan_module_t m = { .identity = "pd:four@0.1.0",
        .file = "planned-four", .grants = NAMES, .grant_count = GROUPED };
    char says[PLAN_LINE];
    plan_t p = {};

    (void)snprintf(says, sizeof(says), "It is also declared by '%s'",
        IDENTITIES[i]);
    plan_add(&p, "t 1 1 4 4 %s { uint32_t c; }", NAMES[i]);
    return ((plan_load(&s->w, &p, &m) == 1 && plan_said(says)) || kept_fail(t,
        "after a refused group, another module changes '%s': %s", NAMES[i],
        plan_heard.error));
}

/*
** An entity with only the type of module i is in a table that came after the
** group was refused. The old systems and observers of the module find it.
*/
static bool try_old(grouped_t *s, rules_try_t *t)
{
    static const uint32_t VALUE[2] = { 7, 9 };
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = VALUE };
    uint32_t told = 0;
    uint32_t ran = 0;
    bool ok = true;

    plan_forget();
    for (uint32_t i = 0; ok && i < GROUPED; i++) {
        e.type = plan_find_type(s->w.h.w, NAMES[i]);
        ok = !bridge_spawn(s->w.h.w, IDENTITIES[i], &e.id, 1)
            && !bridge_write(s->w.h.w, IDENTITIES[i], &e, 1);
    }
    ok = (ok && !bridge_run_phase(s->w.h.w, "update"))
        || kept_fail(t, "no phase after a refused group: %s",
        plan_heard.error);
    for (uint32_t i = 0; ok && i < plan_heard.count; i++) {
        const plan_record_t *r = &plan_heard.r[i];

        told += !strcmp(r->text, "told a");
        ran += !strcmp(r->text, "ran") && r->arg[0] == 2 && r->arg[1] == 2;
    }
    return ((ok && told == GROUPED && ran == GROUPED) || kept_fail(t, "after "
        "a refused group, %u observers hear of an entity and %u systems walk "
        "2 rows", told, ran))
        && (schedule_place(IDENTITIES[0], "sa") < schedule_place(
            "pc:three@0.1.0", "sa") || kept_fail(t, "after a refused group, "
            "'%s' does not run before '%s'", PAIR.before, PAIR.after));
}

/*
** No type stays after both modules, in each order. The second one finds
** pa:Out in its init, and pa:Pos in its shutdown.
*/
static bool try_unload(grouped_t *s, uint32_t first, rules_try_t *t)
{
    bridge_world_t *w = s->w.h.w;
    int types;

    if (bridge_unload(w, IDENTITIES[first])
        || bridge_unload(w, IDENTITIES[!first]))
        return (kept_fail(t, "no unload: %s", plan_heard.error));
    types = bridge_count_types(w);
    return (!types || kept_fail(t, "%d types stay after the modules that use "
        "them, '%s' first", types, IDENTITIES[first]));
}

bool rules_kept_grouped(rules_rng_t *r, rules_try_t *t)
{
    static grouped_t s;
    bool ok;

    s = (grouped_t){ .bad = rules_below(r, GROUPED) };
    ok = open_world(&s) || kept_fail(t, "no world for a group: %s",
        plan_heard.error);
    ok = ok && (reload_both(&s, GROUPED_BAD) || kept_fail(t, "a group that "
        "states a type 2 ways is taken"));
    ok = ok && ((reload_both(&s, GROUPED_LEFT)
        && plan_said("no module of the reload declares 'pa:Out' again"))
        || kept_fail(t, "a group that leaves 'pa:Out' as it was: %s",
        plan_heard.error));
    ok = ok && try_other(&s, 0, t) && try_other(&s, 1, t)
        && judge(&s, 8, 9, t) && try_old(&s, t);
    ok = ok && (!reload_both(&s, GROUPED_LESS) || kept_fail(t, "no group: %s",
        plan_heard.error));
    for (uint32_t i = 0; ok && i < GROUPED; i++)
        ok = told(i, t);
    ok = ok && judge(&s, 4, 0, t) && (!reload_both(&s, GROUPED_MORE)
        || kept_fail(t, "no second group: %s", plan_heard.error))
        && judge(&s, 8, 0, t) && try_unload(&s, rules_below(r, 2), t);
    plan_close(&s.w);
    return (ok);
}
