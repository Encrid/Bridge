/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_relay.h"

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
void relay_describe_olds(const relay_trial_t *x, relay_olds_t *o)
{
    char text[PLAN_LINE];

    memset(o->room, 0, sizeof(o->room));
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
    if (x->undescribed)
        return;
    o->size = RELAY_PRIMS[x->old.e.base].size;
    o->align = o->size;
    relay_write_enum(&x->old.e, text, sizeof(text));
    describe(o, "pl:E", BRIDGE_ENUM + x->old.e.bits, text);
}

/* A relay writes its value alone, and a refused one writes no byte. */
static bool writes_past(const relay_trial_t *x)
{
    uint32_t at = x->refusal[0] ? 0 : x->size;

    while (at < RELAY_ROOM && x->out[at] == 0xa5)
        at++;
    return (at < RELAY_ROOM);
}

/* The text of the losses is written only where it fits with its zero. */
static bool keeps_lost(const relay_trial_t *x, const char *lost)
{
    const size_t len = strlen(x->lost);
    size_t at = 0;

    if (!x->refusal[0] && x->lost_room > len) {
        if (strcmp(lost, x->lost))
            return (false);
        at = len + 1;
    }
    while (at < RELAY_TEXT && lost[at] == '#')
        at++;
    return (at == RELAY_TEXT);
}

static bool judge(relay_trial_t *x, int64_t got, const char *lost,
    rules_try_t *t)
{
    const char *kind = RELAY_KIND_NAMES[x->kind];

    if (x->refusal[0] && (got != -1 || !plan_said(x->refusal)))
        snprintf(t->why, sizeof(t->why), "%s: the relay gave %lld and said "
            "'%s', and the rule refuses it with '%s'", kind, (long long)got,
            plan_heard.error, x->refusal);
    else if (!x->refusal[0] && got != (int64_t)strlen(x->lost))
        snprintf(t->why, sizeof(t->why), "%s: the relay gave %lld (%s), and "
            "the rule loses [%s]", kind, (long long)got, plan_heard.error,
            x->lost);
    else if (!keeps_lost(x, lost))
        snprintf(t->why, sizeof(t->why), "%s: a room of %u bytes for the "
            "losses holds [%.100s], and the rule loses [%s]", kind,
            x->lost_room, lost, x->lost);
    else if (!x->refusal[0] && memcmp(x->out, x->want, x->size))
        snprintf(t->why, sizeof(t->why), "%s: the relay gave other bytes "
            "than the rule carries", kind);
    else if (writes_past(x))
        snprintf(t->why, sizeof(t->why), "%s: the relay wrote a byte that is "
            "not of its value", kind);
    return (!t->why[0]);
}

/* Makes the call with a room for the losses, and judges the result. */
bool relay_call(plan_world_t *w, relay_trial_t *x, bridge_relay_t *q,
    rules_try_t *t)
{
    char lost[RELAY_TEXT + 1];

    memset(lost, '#', RELAY_TEXT);
    lost[RELAY_TEXT] = '\0';
    if (x->lost_room)
        q->lost = (bridge_buffer_t){ lost, x->lost_room };
    memset(x->out, 0xa5, RELAY_ROOM);
    plan_forget();
    return (judge(x, bridge_relay(w->h.w, q), lost, t));
}

/*
** Relays the value of trial x, and judges the result by the rule. The save has
** a tag too, whose description has no descriptor. A relay reads the first
** words of a head only, so a head that ends after them gives the same.
*/
bool relay_try(plan_world_t *w, relay_trial_t *x, rules_try_t *t)
{
    static relay_olds_t o;
    bridge_relay_t q;

    relay_describe_olds(x, &o);
    o.size = 0;
    o.align = 1;
    describe(&o, "pl:G", BRIDGE_TAG, "");
    q = (bridge_relay_t){ o.was, o.count, o.len, x->in, { x->out,
        RELAY_ROOM }, {} };
    if (!relay_call(w, x, &q, t))
        return (false);
    for (uint32_t i = 0; i < o.count; i++)
        ((bridge_declared_t *)(void *)o.room[i])->struct_size
            = offsetof(bridge_declared_t, on_unload);
    return (relay_call(w, x, &q, t));
}
