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

/* The read of so many levels needs more than a stack of 16 MB. */
constexpr uint32_t LARGE_DEEP = 65'536;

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

    end(l, at + snprintf(at, 64, "{ %s v; }", held));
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

/* The rule carries no field of the old pl:C. */
static void expect_zeros(relay_trial_t *x)
{
    relay_laid_t now;

    relay_lay(&x->now, &x->now.c, &now);
    x->tag = false;
    x->size = now.size;
    x->refusal[0] = '\0';
    memset(x->want, 0, sizeof(x->want));
}

/* The old pl:C has n fields, and none of them is there now. */
static void add_fields(large_t *l, uint32_t n, relay_trial_t *x)
{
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
    expect_zeros(x);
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
** An old enum counts up from a value below 0 to the most of int8_t, or 1 past
** it, and only the first constant states its value.
*/
static bool try_count(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    const uint32_t what[2])
{
    const uint32_t count = what[0] + INT8_MAX + 1 + what[1];
    large_t l;
    bool ok = take(&l, count);
    char *at;

    expect_tag(x);
    if (ok) {
        add_type(&l, "pl:T", "uint8_t");
        at = begin(&l, "pl:X", 1, BRIDGE_ENUM);
        at += snprintf(at, 32, "int8_t { c0 = -%u", what[0]);
        for (uint32_t i = 1; i < count; i++)
            at += snprintf(at, 32, ", c%u", i);
        end(&l, at + snprintf(at, 32, " }"));
    }
    if (what[1])
        snprintf(x->refusal, RELAY_TEXT, "type 'pl:X': its descriptor counts "
            "up to a constant before '}' that the integer it is cannot hold");
    ok = ok && call(w, x, &l, t);
    drop(&l);
    return (ok);
}

/*
** The losses of the first 11 fields take len bytes with no limit, and the ones
** of the other fields come after them. The text keeps the first 239 bytes.
*/
static bool try_length(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    const uint32_t what[2])
{
    char text[2 * LARGE_LOST];
    size_t len = 0;
    large_t l;
    const bool ok = take(&l, 8);
    char *at = ok ? begin(&l, "pl:C", what[1], BRIDGE_STRUCT) : nullptr;

    expect_tag(x);
    at += ok ? snprintf(at, 32, "{ ") : 0;
    for (uint32_t i = 0; ok && i < what[1]; i++) {
        const int digits = i == 10 ? (int)what[0] - 228 : 12;

        at += snprintf(at, 64, "uint8_t z%0*u; ", digits, i);
        len += (size_t)snprintf(text + len, sizeof(text) - len,
            "%s'pl:C.z%0*u'", i ? ", " : "", digits, i);
    }
    if (ok) {
        end(&l, at + snprintf(at, 32, "}"));
        snprintf(x->lost, LARGE_LOST, "%s", text);
        x->lost_room = LARGE_LOST;
        expect_zeros(x);
    }
    len = ok && call(w, x, &l, t);
    drop(&l);
    return (len);
}

/* A type holds a tag, or a list of tags, which have no bytes. */
static bool try_empty(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    bool list)
{
    large_t l;
    bool ok = take(&l, 3);

    expect_tag(x);
    if (ok) {
        add_type(&l, "pl:T", "uint8_t");
        end(&l, begin(&l, "pl:Y", 0, BRIDGE_TAG));
        add_type(&l, "pl:X", list ? "struct { bridge_items_t head; Y items[4]; }"
            : "Y");
    }
    snprintf(x->refusal, RELAY_TEXT, "type 'pl:X': its descriptor says 'Y', "
        "a type of 0 bytes, at field 'v'");
    ok = ok && call(w, x, &l, t);
    drop(&l);
    return (ok);
}

/*
** A type holds one that has more than 1 description, and the first one counts.
** The others give 2 bytes, which are not in the size of the holder:
** docs/intern/abi/abi_relay_names.c.md.
*/
static bool try_twice(plan_world_t *w, relay_trial_t *x, rules_try_t *t,
    uint32_t more)
{
    large_t l;
    bool ok = take(&l, more + 3);

    expect_tag(x);
    if (ok) {
        add_type(&l, "pl:T", "uint8_t");
        add_type(&l, "pl:X", "Y");
        add_type(&l, "pl:Y", "uint8_t");
    }
    for (uint32_t i = 0; ok && i < more; i++) {
        char *at = begin(&l, "pl:Y", 2, BRIDGE_STRUCT);

        end(&l, at + snprintf(at, 32, "{ uint8_t v; uint8_t w; }"));
    }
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
    static uint32_t deep;
    const bool deepest = t->seed % 8 == 1;
    const uint32_t depths[4] = { LARGE_LEVELS, LARGE_LEVELS + 1,
        LARGE_LEVELS + 2 + rules_below(r, 90), 4096 + rules_below(r, 3000) };
    bool ok = try_lost(w, x, t) && (!deepest || try_deep(w, x, t,
        (uint32_t[3]){ LARGE_DEEP }));

    deep += deepest;
    rules_need("types of the most levels", deep);
    ok = ok && try_empty(w, x, t, false) && try_empty(w, x, t, true);
    for (uint32_t i = 1; ok && i < 8; i++)
        ok = try_twice(w, x, t, i);
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = try_count(w, x, t, (uint32_t[2]){ 1 + rules_below(r, 128), i });
    for (uint32_t i = 0; ok && i < 14; i++)
        ok = try_length(w, x, t, (uint32_t[2]){ 236 + i / 2, 11 + i % 2 });
    for (uint32_t i = 0; ok && i < 12; i++)
        ok = try_deep(w, x, t, (uint32_t[3]){ depths[i / 3], i % 3,
            rules_below(r, 64) });
    for (uint32_t i = 0; ok && i < LARGES; i++)
        ok = try_large(w, x, t, (uint32_t[2]){ i, 4096
            + rules_below(r, 32768) });
    return (ok);
}
