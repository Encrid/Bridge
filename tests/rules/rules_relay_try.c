/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_relay.h"

typedef struct {
    alignas(8) uint8_t room[3][1024];
    bridge_buffer_t was[3];
    uint32_t count;
    uint32_t len;
    uint32_t size;
    uint32_t align;
} relay_olds_t;

/* Adds an old description, as bridge_describe writes one. */
static void describe(relay_olds_t *o, const char *name, enum bridge_kind kind,
    const char *desc)
{
    bridge_description_t *d = (void *)o->room[o->count];
    uint32_t n = (uint32_t)strlen(name);
    uint32_t k = (uint32_t)strlen(desc);

    memset(d, 0, sizeof(*d));
    d->declaration = (bridge_declared_t){
        .struct_size = sizeof(bridge_description_t), .name = sizeof(*d),
        .name_len = n, .kind = kind, .size = o->size, .align = o->align,
        .desc = (uint32_t)sizeof(*d) + n, .desc_len = k };
    memcpy(o->room[o->count] + sizeof(*d), name, n);
    memcpy(o->room[o->count] + sizeof(*d) + n, desc, k);
    o->was[o->count] = (bridge_buffer_t){ d, sizeof(*d) + n + k };
    if (!o->count)
        o->len = o->size;
    o->count++;
}

static void describe_struct(relay_olds_t *o, const relay_types_t *t,
    const relay_struct_t *s, const char *name)
{
    char text[PLAN_LINE];
    relay_laid_t l;

    relay_lay(t, s, &l);
    relay_write_struct(s, text, sizeof(text));
    o->size = l.size;
    o->align = l.align;
    describe(o, name, BRIDGE_STRUCT, text);
}

static void describe_list(relay_olds_t *o, const relay_types_t *t)
{
    char text[PLAN_LINE];
    relay_laid_t l;

    relay_lay_list(t, &l);
    relay_write_list(&t->l, text, sizeof(text));
    o->size = l.size;
    o->align = l.align;
    describe(o, "pl:L", BRIDGE_STRUCT, text);
}

/* The old descriptions of trial x: the type it relays comes first. */
static void describe_olds(const relay_trial_t *x, relay_olds_t *o)
{
    char text[PLAN_LINE];

    o->count = 0;
    o->size = 4;
    o->align = 4;
    if (x->tag) {
        describe(o, "pl:T", BRIDGE_STRUCT, "{ int32_t a; }");
        return;
    }
    if (x->on_list)
        describe_list(o, &x->old);
    else if (!x->on_enum)
        describe_struct(o, &x->old, &x->old.c, "pl:C");
    if (!x->on_enum)
        describe_struct(o, &x->old, &x->old.n, "pl:N");
    o->size = RELAY_PRIMS[x->old.e.base].size;
    o->align = o->size;
    relay_write_enum(&x->old.e, text, sizeof(text));
    describe(o, "pl:E", BRIDGE_ENUM, text);
}

static bool judge(relay_trial_t *x, int64_t got, const char *lost,
    rules_try_t *t)
{
    const char *kind = RELAY_KIND_NAMES[x->kind];

    if (x->refusal[0] && got == -1)
        printf("relay: %s\n", plan_heard.error);
    if (x->refusal[0] && (got != -1 || !plan_said(x->refusal)))
        snprintf(t->why, sizeof(t->why), "%s: the relay gave %lld and said "
            "'%s', and the rule refuses it with '%s'", kind, (long long)got,
            plan_heard.error, x->refusal);
    else if (!x->refusal[0] && (got != (int64_t)strlen(x->lost)
        || strcmp(lost, x->lost)))
        snprintf(t->why, sizeof(t->why), "%s: the relay gave %lld, lost "
            "[%s] (%s), and the rule loses [%s]", kind, (long long)got, lost,
            plan_heard.error, x->lost);
    else if (!x->refusal[0] && memcmp(x->out, x->want, x->size))
        snprintf(t->why, sizeof(t->why), "%s: the relay gave other bytes "
            "than the rule carries", kind);
    return (!t->why[0]);
}

/* Relays the value of trial x, and judges the result by the rule. */
bool relay_try(plan_world_t *w, relay_trial_t *x, rules_try_t *t)
{
    static relay_olds_t o;
    char lost[RELAY_TEXT] = "";
    bridge_relay_t q;
    int64_t got;

    describe_olds(x, &o);
    q = (bridge_relay_t){ o.was, o.count, o.len, x->in, { x->out,
        RELAY_ROOM }, { lost, sizeof(lost) } };
    memset(x->out, 0xa5, RELAY_ROOM);
    plan_forget();
    got = bridge_relay(w->h.w, &q);
    return (judge(x, got, lost, t));
}
