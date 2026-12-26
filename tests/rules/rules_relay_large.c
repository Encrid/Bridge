/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_cut_test.h"
#include "rules_relay.h"

constexpr uint32_t LARGE_STEPS = 8;
constexpr uint32_t LARGE_LEVELS = 64;
constexpr uint32_t LARGE_LOST = 240;

/* The descriptions of a crafted save, in the memory of 1 block. */
typedef struct {
    uint8_t *room;
    size_t used;
    bridge_buffer_t *was;
    uint32_t count;
    uint8_t *value;
} large_t;

/* What a crafted save has many of. */
enum large : uint32_t {
    LARGE_TYPES,
    LARGE_RENAMES,
    LARGE_CONSTANTS,
    LARGE_FIELDS,
    LARGES
};

static bool take(large_t *l, uint32_t n)
{
    *l = (large_t){ calloc(n + 8u, 192), 0, calloc(n + 8u, sizeof(*l->was)),
        0, calloc(n + 8u, 1) };
    return (l->room && l->was && l->value);
}

static void drop(large_t *l)
{
    free(l->room);
    free(l->was);
    free(l->value);
}

/* Begins the next description. The caller adds the text of its descriptor. */
static char *begin(large_t *l, const char *name, uint32_t size,
    enum bridge_kind kind)
{
    bridge_description_t *d = (void *)(l->room + l->used);
    char *at = (char *)(d + 1);
    const uint32_t n = (uint32_t)snprintf(at, 32, "%s", name);

    d->declaration = (bridge_declared_t){ .struct_size = sizeof(*d),
        .name = sizeof(*d), .name_len = n, .kind = kind, .size = size,
        .align = kind == BRIDGE_ENUM ? size : 1, .desc = (uint32_t)sizeof(*d) + n };
    l->was[l->count].at = d;
    return (at + n);
}

static void end(large_t *l, const char *at)
{
    bridge_description_t *d = (void *)(l->room + l->used);
    const size_t len = (size_t)(at - (const char *)d);

    d->declaration.desc_len = (uint32_t)len - d->declaration.desc;
    l->was[l->count].len = len;
    l->count++;
    l->used += (len + 7) / 8 * 8;
}

static void add_type(large_t *l, const char *name, const char *held)
{
    char *at = begin(l, name, 1, BRIDGE_STRUCT);

    end(l, at + snprintf(at, 32, "{ %s v; }", held));
}

/* n types of 1 field, and all of them hold the last one. */
static void add_types(large_t *l, uint32_t n)
{
    char name[32];

    for (uint32_t i = 0; i < n; i++) {
        snprintf(name, sizeof(name), "pl:X%u", i);
        add_type(l, name, "Y");
    }
    add_type(l, "pl:Y", "uint8_t");
}

/* 1 type with n old names of its field. */
static void add_renames(large_t *l, uint32_t n)
{
    char *at = begin(l, "pl:X", 1, BRIDGE_STRUCT);

    at += snprintf(at, 32, "{ char v; } was { v");
    for (uint32_t i = 0; i < n; i++)
        at += snprintf(at, 32, " o%u", i);
    end(l, at + snprintf(at, 32, "; }"));
}

static void add_constants(large_t *l, uint32_t n)
{
    char *at = begin(l, "pl:X", 4, BRIDGE_ENUM);

    at += snprintf(at, 32, "int32_t { ");
    for (uint32_t i = 0; i < n; i++)
        at += snprintf(at, 32, "%sc%u", i ? ", " : "", n - i);
    end(l, at + snprintf(at, 32, " }"));
}

/* The old pl:C has n fields, and none of them is there now. */
static void add_fields(large_t *l, uint32_t n, relay_trial_t *x)
{
    relay_laid_t now;
    char *at = begin(l, "pl:C", n, BRIDGE_STRUCT);
    size_t lost = 0;

    at += snprintf(at, 32, "{ ");
    for (uint32_t i = 0; i < n; i++) {
        at += snprintf(at, 32, "uint8_t zz%u; ", i);
        if (lost < LARGE_LOST)
            lost += (size_t)snprintf(x->lost + lost, LARGE_LOST - lost,
                "%s'pl:C.zz%u'", i ? ", " : "", i);
    }
    end(l, at + snprintf(at, 32, "}"));
    relay_lay(&x->now, &x->now.c, &now);
    x->tag = false;
    x->size = now.size;
    x->refusal[0] = '\0';
    memset(x->want, 0, sizeof(x->want));
}

/*
** Relays the first description of l. The value of pl:T was a struct and is a
** tag now, so a good set of it ends at that refusal.
*/
static bool call(plan_world_t *w, relay_trial_t *x, const large_t *l,
    rules_try_t *t)
{
    const bridge_description_t *d = l->was[0].at;
    bridge_relay_t q = { l->was, l->count, d->declaration.size, l->value,
        { x->out, RELAY_ROOM }, {} };

    return (relay_call(w, x, &q, t));
}

static void expect_tag(relay_trial_t *x)
{
    x->tag = true;
    x->on_enum = false;
    x->on_list = false;
    x->lost_room = RELAY_TEXT;
    relay_expect(x);
}

/* The steps of the relay are in a bound that grows as the bytes of the set. */
static bool try_large(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    const uint32_t what[2])
{
    large_t l;
    const uint32_t n = what[1];
    uint64_t steps = cut_work();
    bool ok = take(&l, n);

    expect_tag(x);
    if (ok && what[0] != LARGE_FIELDS)
        add_type(&l, "pl:T", "uint8_t");
    if (ok && what[0] == LARGE_TYPES)
        add_types(&l, n);
    if (ok && what[0] == LARGE_RENAMES)
        add_renames(&l, n);
    if (ok && what[0] == LARGE_CONSTANTS)
        add_constants(&l, n);
    if (ok && what[0] == LARGE_FIELDS)
        add_fields(&l, n, x);
    ok = ok && call(w, x, &l, t);
    steps = cut_work() - steps;
    drop(&l);
    if (!ok || (steps <= LARGE_STEPS * (uint64_t)l.used && !steps
        == !cut_ticks(1)))
        return (ok);
    snprintf(t->why, sizeof(t->why), "a set %u of %u items has %llu bytes, "
        "and its relay takes %llu steps", what[0], n,
        (unsigned long long)l.used, (unsigned long long)steps);
    return (false);
}

/*
** n types that hold one another, after pl:T: the outer ones first, the inner
** ones first, or in any order. More than 64 levels are refused.
*/
static bool try_deep(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    const uint32_t what[3])
{
    const uint32_t n = what[0];
    char name[32];
    char held[32];
    large_t l;
    bool ok = take(&l, n);

    expect_tag(x);
    if (ok)
        add_type(&l, "pl:T", "uint8_t");
    for (uint32_t i = 0; ok && i < n; i++) {
        const uint32_t k = !what[1] ? i : what[1] == 1 ? n - 1 - i
            : (uint32_t)(((uint64_t)i * 7919 + what[2]) % n);

        snprintf(name, sizeof(name), "pl:X%u", k);
        snprintf(held, sizeof(held), "X%u", k + 1);
        add_type(&l, name, k + 1 < n ? held : "uint8_t");
    }
    if (n > LARGE_LEVELS)
        snprintf(x->refusal, RELAY_TEXT, "the descriptions hold one another "
            "more than %u deep", LARGE_LEVELS);
    ok = ok && call(w, x, &l, t);
    drop(&l);
    return (ok);
}

/* A type holds one with no description, whose name comes after each other. */
static bool try_lost(plan_world_t *w, relay_trial_t *x, rules_try_t *t)
{
    large_t l;
    bool ok = take(&l, 2);

    expect_tag(x);
    if (ok) {
        add_type(&l, "pl:T", "uint8_t");
        add_type(&l, "pl:X", "Y");
    }
    snprintf(x->refusal, RELAY_TEXT, "type 'pl:X': its descriptor says 'Y', "
        "which is neither a type a field can be");
    ok = ok && call(w, x, &l, t);
    drop(&l);
    return (ok);
}

/*
** The old descriptions of a save that nobody checked: many types, old names,
** constants or fields, and types that hold one another too deep.
*/
bool relay_try_large(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    rules_rng_t *r)
{
    const uint32_t depths[4] = { LARGE_LEVELS, LARGE_LEVELS + 1,
        LARGE_LEVELS + 2 + rules_below(r, 90), 4096 + rules_below(r, 3000) };
    bool ok = try_lost(w, x, t);

    for (uint32_t i = 0; ok && i < 12; i++)
        ok = try_deep(w, x, t, (uint32_t[3]){ depths[i / 3], i % 3,
            rules_below(r, 64) });
    for (uint32_t i = 0; ok && i < LARGES; i++)
        ok = try_large(w, x, t, (uint32_t[2]){ i, 4096
            + rules_below(r, 32768) });
    return (ok);
}
