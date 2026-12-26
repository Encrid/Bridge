/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_relay.h"

const relay_prim_t RELAY_PRIMS[10] = { { "int8_t", 1 }, { "uint8_t", 1 },
    { "int16_t", 2 }, { "uint16_t", 2 }, { "int32_t", 4 }, { "uint32_t", 4 },
    { "int64_t", 8 }, { "uint64_t", 8 }, { "float", 4 }, { "double", 8 } };

/*
** An enum of 16 or 32 bits, or a bitmask of 16 to 64, of 3 to 5 constants that
** rise from 0 to 2.
*/
static void make_enum(relay_enum_t *e, rules_rng_t *r)
{
    int32_t v = (int32_t)rules_below(r, 3);

    *e = (relay_enum_t){ .base = (uint8_t)(2 + rules_below(r, 4)),
        .bits = rules_below(r, 2), .n = 3 + rules_below(r, 3) };
    if (e->bits)
        e->base = (uint8_t)(3 + 2 * rules_below(r, 3));
    for (uint32_t i = 0; i < e->n; i++) {
        snprintf(e->names[i], sizeof(e->names[i]), "K%u", i);
        e->values[i] = v;
        v += 1 + (int32_t)rules_below(r, 3);
    }
}

static void make_nested(relay_struct_t *s, rules_rng_t *r)
{
    *s = (relay_struct_t){ .n = 2 + rules_below(r, 5) };
    for (uint32_t i = 0; i < s->n; i++) {
        s->f[i] = (relay_field_t){ .prim = (uint8_t)rules_below(r, 10),
            .count = 1, .what = RELAY_PRIM };
        snprintf(s->f[i].name, sizeof(s->f[i].name), "x%u", i);
    }
}

/*
** Field i of the role: 0 of pl:N, 1 of pl:E, 2 an array, 3 the field fr,
** else a number.
*/
static void set_field(relay_field_t *f, uint32_t role, uint32_t i,
    rules_rng_t *r)
{
    *f = (relay_field_t){ .prim = (uint8_t)rules_below(r, 10), .count = 1,
        .what = RELAY_PRIM };
    snprintf(f->name, sizeof(f->name), "f%u", i);
    if (role == 0)
        f->what = RELAY_NESTED;
    else if (role == 1)
        f->what = RELAY_ENUM;
    else if (role == 2)
        f->count = (uint8_t)(2 + rules_below(r, 3));
    if (role == 3)
        snprintf(f->name, sizeof(f->name), "fr");
}

static void make_component(relay_struct_t *c, rules_rng_t *r)
{
    relay_field_t roles[6];

    *c = (relay_struct_t){ .n = 5 + rules_below(r, 2), .renames = 1
        + rules_below(r, 3) };
    for (uint32_t i = 0; i < 6; i++)
        roles[i].count = (uint8_t)i;
    relay_shuffle(roles, c->n, r);
    for (uint32_t i = 0; i < c->n; i++)
        set_field(&c->f[i], roles[i].count, i, r);
}

/* The items of the list of pl:L: a number, pl:N or pl:E, 1 to 4 of them. */
void relay_make_list(relay_field_t *f, rules_rng_t *r)
{
    *f = (relay_field_t){ "items", (uint8_t)rules_below(r, 10),
        (uint8_t)(1 + rules_below(r, 4)),
        (enum relay_what)rules_below(r, 3) };
}

void relay_make(relay_types_t *t, rules_rng_t *r)
{
    make_enum(&t->e, r);
    make_nested(&t->n, r);
    make_component(&t->c, r);
    relay_make_list(&t->l, r);
}
