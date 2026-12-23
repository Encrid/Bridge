/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_reload.h"

static void remove_at(relay_struct_t *s, uint32_t at)
{
    for (uint32_t i = at; i + 1 < s->n; i++)
        s->f[i] = s->f[i + 1];
    s->n--;
}

/*
** A reload whose pl:N lacks a field of the old one loses it in each row of
** pl:C, which states no loss: the reload is refused, and each row stays.
*/
bool reload_lose_nested(reload_world_t *s, rules_try_t *t, rules_rng_t *r)
{
    relay_types_t next = s->x.now;
    uint32_t k = rules_below(r, next.n.n);
    char want[RELAY_TEXT];
    uint32_t at = 0;

    while (at + 1 < next.c.n && next.c.f[at].what != RELAY_NESTED)
        at++;
    snprintf(want, sizeof(want), "type 'pl:C' has another component layout "
        "here, and %u rows would lose 'pl:C.%s.%s'", s->count,
        next.c.f[at].name, next.n.f[k].name);
    remove_at(&next.n, k);
    if (!reload_load(s, &next, nullptr, 0) || !plan_said(want))
        snprintf(t->why, sizeof(t->why), "nested-field-removed: the reload "
            "said '%s', and the rule refuses it with '%s'", plan_heard.error,
            want);
    s->reached[0] += !t->why[0];
    return (!t->why[0] && reload_check_rows(s, t, "nested-field-removed"));
}

static bool load_holder(reload_world_t *s, rules_try_t *t)
{
    plan_t p = {};
    plan_module_t b = { .identity = "pl:b@0.1.0", .file = "planned-two" };
    relay_laid_t l;

    relay_lay(&s->x.now, &s->x.now.n, &l);
    plan_add(&p, "t 1 1 %u %u pl:Y { N m; }", l.size, l.align);
    if (!plan_load(&s->w, &p, &b))
        return (true);
    snprintf(t->why, sizeof(t->why), "no module pl:b: %s", plan_heard.error);
    return (false);
}

/*
** Module pl:b declares pl:Y, which has a field of pl:N. A reload of pl:a that
** changes pl:N is refused, and names pl:Y and its module.
*/
bool reload_hold(reload_world_t *s, rules_try_t *t, rules_rng_t *r)
{
    relay_types_t next = s->x.now;
    const char *want = "type 'pl:N' has another component layout here, and "
        "'pl:Y', which module 'pl:b@0.1.0' declares, has a field of it";

    if (!load_holder(s, t))
        return (false);
    next.n.f[next.n.n++] = (relay_field_t){ "xg",
        (uint8_t)rules_below(r, 10), 1, RELAY_PRIM };
    if (!reload_load(s, &next, nullptr, 0) || !plan_said(want))
        snprintf(t->why, sizeof(t->why), "held-by-another-module: the reload "
            "said '%s', and the rule refuses it with '%s'", plan_heard.error,
            want);
    (void)bridge_unload(s->w.h.w, "pl:b@0.1.0");
    s->reached[1] += !t->why[0];
    return (!t->why[0] && reload_check_rows(s, t, "held-by-another-module"));
}

/*
** A reload whose pl:C lacks a number field of the old one, and states the
** loss of it: each row drops that value and keeps the rest.
*/
bool reload_state_loss(reload_world_t *s, rules_try_t *t, rules_rng_t *r)
{
    relay_types_t next = s->x.now;
    uint32_t k = relay_pick(&next.c, r, 1);
    char loss[32];
    const char *losses[1] = { loss };

    snprintf(loss, sizeof(loss), "pl:C.%s", next.c.f[k].name);
    remove_at(&next.c, k);
    if (reload_load(s, &next, losses, 1)) {
        snprintf(t->why, sizeof(t->why), "loss-stated: the reload was "
            "refused: %s", plan_heard.error);
        return (false);
    }
    s->x.old = s->x.now;
    s->x.now = next;
    for (uint32_t i = 0; i < s->count; i++) {
        memcpy(s->x.in, s->rows[i], RELAY_ROOM);
        relay_expect(&s->x);
        memcpy(s->rows[i], s->x.want, RELAY_ROOM);
    }
    s->reached[2]++;
    return (reload_check_rows(s, t, "loss-stated"));
}
