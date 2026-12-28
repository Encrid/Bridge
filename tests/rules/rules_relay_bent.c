/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_relay.h"

/* What is wrong with a call: a word of it, or 1 of its descriptions. */
enum bend : uint32_t {
    BEND_NO_WAS,
    BEND_NO_VALUE,
    BEND_NO_ROOM,
    BEND_LEN,
    BEND_ROOM,
    BEND_NAME,
    BEND_SHORT,
    BEND_LONG,
    BEND_ODD,
    BEND_SIZE,
    BEND_TEXT,
    BEND_ITSELF,
    BEND_TWICE,
    BEND_RENAMES,
    BENDS
};

/* The most bytes of a name: docs/extern/bridge_abi.h.md, name_len. */
constexpr uint32_t RELAY_NAME_MOST = 127;

typedef struct {
    relay_trial_t *x;
    relay_olds_t *o;
    bridge_relay_t *q;
    rules_rng_t *r;
} bending_t;

static bridge_declared_t *get_old(const bending_t *b, uint32_t i)
{
    return (&((bridge_description_t *)(void *)b->o->room[i])->declaration);
}

static void bend_len(const bending_t *b, const char *name)
{
    const uint32_t len = b->q->len;

    b->q->len = rules_below(b->r, 2) ? len - 1
        : len + 1 + rules_below(b->r, 90);
    snprintf(b->x->refusal, RELAY_TEXT, "the value has %u bytes, and '%s' "
        "had %u", b->q->len, name, len);
}

static void bend_room(const bending_t *b, const char *name)
{
    b->q->out.len = rules_below(b->r, 2) ? b->x->size - 1
        : rules_below(b->r, b->x->size);
    snprintf(b->x->refusal, RELAY_TEXT, "a room of %u bytes holds no value "
        "of '%s': it has %u", (uint32_t)b->q->out.len, name, b->x->size);
}

/* A wrong word of the call, whose descriptions are good. */
static void bend_call(const bending_t *b, enum bend k)
{
    char name[8] = "";
    bridge_declared_t *d = get_old(b, 0);
    char *old = (char *)b->o->room[0] + d->name;

    memcpy(name, old, d->name_len);
    if (k == BEND_NO_WAS && rules_below(b->r, 2))
        b->q->was = nullptr;
    else if (k == BEND_NO_WAS)
        b->q->was_count = 0;
    if (k == BEND_NO_VALUE)
        b->q->bytes = nullptr;
    if (k == BEND_NO_ROOM)
        b->q->out.at = nullptr;
    snprintf(b->x->refusal, RELAY_TEXT, "it gives no %s", k == BEND_NO_WAS
        ? "description" : k == BEND_NO_VALUE ? "value" : "room");
    if (k == BEND_LEN)
        bend_len(b, name);
    if (k == BEND_ROOM)
        bend_room(b, name);
    if (k != BEND_NAME)
        return;
    old[d->name_len - 1] = 'Q';
    snprintf(b->x->refusal, RELAY_TEXT, "no type 'pl:Q' is in the world");
}

/* Spoils 1 of the things that bridge_describe always writes. */
static void bend_odd(const bending_t *b, uint32_t i)
{
    bridge_declared_t *d = get_old(b, i);
    bridge_buffer_t *was = &b->o->was[i];

    switch (rules_below(b->r, 7)) {
        case 0: d->name_len = 0; break;
        case 1: d->name_len = 128 + rules_below(b->r, 90);
            was->len = sizeof(b->o->room[i]); break;
        case 2: d->kind = (enum bridge_kind)0; break;
        case 3: d->kind = (enum bridge_kind)(BRIDGE_TAG + 1
            + rules_below(b->r, 90)); break;
        case 4: d->name = (uint32_t)was->len - d->name_len + 1; break;
        case 5: d->desc = (uint32_t)was->len - d->desc_len + 1; break;
        default: b->o->room[i][d->name + 2] = '_'; break;
    }
    snprintf(b->x->refusal, RELAY_TEXT, "description %u is not one that "
        "bridge_describe wrote", i);
}

/* A description that is no whole one, or of a later Bridge. */
static void bend_head(const bending_t *b, uint32_t i, enum bend k)
{
    bridge_declared_t *d = get_old(b, i);
    bridge_buffer_t *was = &b->o->was[i];
    const uint32_t how = rules_below(b->r, 4);

    snprintf(b->x->refusal, RELAY_TEXT, "description %u is shorter than a "
        "description", i);
    if (k == BEND_LONG) {
        d->struct_size += 1 + rules_below(b->r, 900);
        snprintf(b->x->refusal, RELAY_TEXT, "description %u has %u bytes, "
            "and this Bridge reads %u at most", i, d->struct_size,
            (uint32_t)sizeof(bridge_description_t));
        if (d->struct_size % 2)
            was->len = sizeof(d->struct_size);
    } else if (!how)
        was->at = nullptr;
    else if (how == 1)
        d->struct_size = rules_below(b->r, 32);
    else
        was->len = how == 2 ? sizeof(bridge_description_t) - 1
            : rules_below(b->r, 4);
}

/* 2 fields or 2 constants of one name, with another between them or not. */
static void bend_twice(const bending_t *b, uint32_t i, const char *name)
{
    bridge_declared_t *d = get_old(b, i);
    char *at = (char *)b->o->room[i] + d->desc;
    static const char *const TWICE[2][4] = { [0] = { [BRIDGE_STRUCT]
        = "{ char a; char a; }", [BRIDGE_ENUM] = "int32_t { a, a }",
        [BRIDGE_BITMASK] = "uint32_t { a = 1, a = 2 }" }, [1] = {
        [BRIDGE_STRUCT] = "{ char a; char b; char a; }", [BRIDGE_ENUM]
        = "int32_t { a, b, a }", [BRIDGE_BITMASK]
        = "uint32_t { a = 1, b = 2, a = 4 }" } };

    d->desc_len = (uint32_t)snprintf(at, 64, "%s",
        TWICE[rules_below(b->r, 2)][d->kind]);
    b->o->was[i].len = d->desc + d->desc_len;
    snprintf(b->x->refusal, RELAY_TEXT, "type '%s': its descriptor names "
        "'a' twice", name);
}

/* The old names of an old description have no end. */
static void bend_renames(const bending_t *b, uint32_t i, const char *name)
{
    static const char *const RENAMES[3] = { "", "a b", "a b; c d; a" };
    bridge_declared_t *d = get_old(b, i);

    d->kind = BRIDGE_STRUCT;
    d->desc_len = (uint32_t)snprintf((char *)b->o->room[i] + d->desc, 64,
        "{ char a; } was { %s", RENAMES[rules_below(b->r, 3)]);
    b->o->was[i].len = d->desc + d->desc_len;
    snprintf(b->x->refusal, RELAY_TEXT, "type '%s': its descriptor says 'the "
        "end of it' where a rename ends", name);
}

/* A description whose text does not make the type that it states. */
static void bend_type(const bending_t *b, uint32_t i, enum bend k)
{
    bridge_declared_t *d = get_old(b, i);
    char *at = (char *)b->o->room[i];
    const uint32_t size = d->size;
    const uint32_t align = d->align;
    char name[8] = "";

    memcpy(name, at + d->name, d->name_len);
    if (k == BEND_SIZE && rules_below(b->r, 2))
        d->size += 1 + rules_below(b->r, 90);
    else if (k == BEND_SIZE)
        d->align *= 2;
    snprintf(b->x->refusal, RELAY_TEXT, "type '%s' is %u bytes aligned to "
        "%u, and its descriptor makes it %u aligned to %u", name, d->size,
        d->align, size, align);
    if (k == BEND_TEXT) {
        at[d->desc] = '(';
        snprintf(b->x->refusal, RELAY_TEXT, "type '%s': its descriptor "
            "begins with '(", name);
    }
    if (k == BEND_TWICE)
        bend_twice(b, i, name);
    if (k == BEND_RENAMES)
        bend_renames(b, i, name);
    if (k != BEND_ITSELF)
        return;
    d->kind = BRIDGE_STRUCT;
    d->desc_len = (uint32_t)snprintf(at + d->desc, 32, "{ %s x; }",
        name + 3);
    b->o->was[i].len = d->desc + d->desc_len;
    snprintf(b->x->refusal, RELAY_TEXT, "type '%s' holds itself", name);
}

static void bend(const bending_t *b, enum bend k)
{
    const uint32_t i = rules_below(b->r, b->o->count);

    if (k < BEND_SHORT)
        bend_call(b, k);
    else if (k < BEND_ODD)
        bend_head(b, i, k);
    else if (k == BEND_ODD)
        bend_odd(b, i);
    else
        bend_type(b, i, k);
}

/* The first description has a name of the most bytes, which no type has. */
static bool try_long_name(const bending_t *b, plan_world_t *w, rules_try_t *t)
{
    char *at = (char *)b->o->room[0];
    bridge_declared_t *d = get_old(b, 0);

    relay_describe_olds(b->x, b->o);
    memmove(at + d->name + RELAY_NAME_MOST, at + d->desc, d->desc_len);
    memset(at + d->name, 'q', RELAY_NAME_MOST);
    memcpy(at + d->name, "pl:", 3);
    d->name_len = RELAY_NAME_MOST;
    d->desc = d->name + RELAY_NAME_MOST;
    b->o->was[0].len = d->desc + d->desc_len;
    snprintf(b->x->refusal, RELAY_TEXT, "no type '%.*s' is in the world",
        (int)RELAY_NAME_MOST, at + d->name);
    return (relay_call(w, b->x, b->q, t));
}

/* Each description ends with its head, so its texts are not in it. */
static bool try_ends(const bending_t *b, plan_world_t *w, rules_try_t *t)
{
    bool ok = true;

    for (uint32_t i = 0; ok && i < b->o->count; i++) {
        relay_describe_olds(b->x, b->o);
        b->o->was[i].len = get_old(b, i)->struct_size;
        snprintf(b->x->refusal, RELAY_TEXT, "description %u is not one that "
            "bridge_describe wrote", i);
        ok = relay_call(w, b->x, b->q, t);
    }
    return (ok);
}

/* A zero byte at each place of the name of each description. */
static bool try_zeros(const bending_t *b, plan_world_t *w, rules_try_t *t)
{
    const uint32_t count = b->o->count;
    bridge_declared_t *d;
    bool ok = true;

    for (uint32_t i = 0; ok && i < count; i++) {
        d = get_old(b, i);
        for (uint32_t k = 0; ok && k < d->name_len; k++) {
            relay_describe_olds(b->x, b->o);
            b->o->room[i][d->name + k] = 0;
            snprintf(b->x->refusal, RELAY_TEXT, "description %u is not one "
                "that bridge_describe wrote", i);
            ok = relay_call(w, b->x, b->q, t);
        }
    }
    return (ok);
}

/*
** Calls bridge_relay for trial x with 1 wrong thing in the call, 1 time for
** each: it is refused with its text of *A relay refused*, before anything
** that the trial itself changed.
*/
bool relay_try_bent(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    rules_rng_t *r)
{
    static relay_olds_t o;
    bridge_relay_t q;
    const bending_t b = { x, &o, &q, r };
    bool ok = true;

    for (uint32_t k = 0; ok && k < BENDS; k++) {
        if (k == BEND_ROOM && x->tag)
            continue;
        relay_describe_olds(x, &o);
        q = (bridge_relay_t){ o.was, o.count, o.len, x->in, { x->out,
            RELAY_ROOM }, {} };
        bend(&b, k);
        ok = relay_call(w, x, &q, t);
    }
    relay_describe_olds(x, &o);
    q = (bridge_relay_t){ o.was, o.count, o.len, x->in, { x->out,
        RELAY_ROOM }, {} };
    return (ok && try_zeros(&b, w, t) && try_ends(&b, w, t)
        && try_long_name(&b, w, t));
}
