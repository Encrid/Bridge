/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_declare.h"

static const char *const ENUM_BASES[4] = { "int8_t", "uint8_t", "int16_t",
    "uint16_t" };
static const char *const BITS_BASES[3] = { "uint8_t", "uint16_t",
    "uint64_t" };
static const uint32_t ENUM_SIZES[4] = { 1, 1, 2, 2 };
static const uint32_t BITS_SIZES[3] = { 1, 2, 8 };

/*
** An enum of 8 or 16 bits, and a bitmask of 8, 16 or 64 bits: so a width
** of 4 bytes for each would be wrong. Values rise, or are distinct bits.
*/
static void make_consts(declare_consts_t *c, rules_rng_t *r, bool bits)
{
    uint32_t base = rules_below(r, bits ? 3 : 4);
    int64_t v = bits ? 1 : (int64_t)rules_below(r, 3);

    *c = (declare_consts_t){ bits ? BITS_BASES[base] : ENUM_BASES[base],
        bits ? BITS_SIZES[base] : ENUM_SIZES[base], {}, {},
        2 + rules_below(r, 3) };
    for (uint32_t i = 0; i < c->n; i++) {
        snprintf(c->names[i], sizeof(c->names[i]), "%c%u", bits ? 'M' : 'K',
            i);
        c->values[i] = v;
        v = bits ? v << (1 + rules_below(r, 2)) : v + 1
            + (int64_t)rules_below(r, 3);
    }
}

static void set_field(declare_field_t *f, const char *name,
    enum declare_what what, uint8_t prim)
{
    *f = (declare_field_t){ .prim = prim, .count = 1, .what = what };
    snprintf(f->name, sizeof(f->name), "%s", name);
}

/* pl:N starts with a field of 4 or 8 bytes, so it is aligned to 4 or 8. */
static void make_nested(declare_struct_t *n, rules_rng_t *r)
{
    static const uint8_t WIDE[5] = { 4, 5, 6, 8, 9 };

    n->n = 2;
    set_field(&n->f[0], "x0", DECLARE_PRIM, WIDE[rules_below(r, 5)]);
    set_field(&n->f[1], "x1", DECLARE_PRIM, (uint8_t)rules_below(r, 10));
}

/*
** pl:C has a field of each kind, in a random order. It starts with a byte in
** 3 of 4 seeds, so the field after it needs padding.
*/
static void make_component(declare_struct_t *c, rules_rng_t *r)
{
    declare_field_t keep;
    uint32_t first;
    uint32_t k;

    c->n = 9;
    set_field(&c->f[0], "f0", DECLARE_PRIM, 1);
    set_field(&c->f[1], "n", DECLARE_NESTED, 0);
    set_field(&c->f[2], "e", DECLARE_ENUM, 0);
    set_field(&c->f[3], "b", DECLARE_BITS, 0);
    set_field(&c->f[4], "g", DECLARE_PRIM, (uint8_t)rules_below(r, 10));
    set_field(&c->f[5], "a", DECLARE_PRIM, (uint8_t)rules_below(r, 10));
    c->f[5].count = (uint8_t)(2 + rules_below(r, 3));
    set_field(&c->f[6], "l", DECLARE_LIST, (uint8_t)rules_below(r, 10));
    c->f[6].count = (uint8_t)(1 + rules_below(r, 4));
    set_field(&c->f[7], "t", DECLARE_TEXT, 0);
    set_field(&c->f[8], "r", DECLARE_REF, (uint8_t)rules_below(r, 3));
    first = rules_below(r, 4) ? 1 : 0;
    for (uint32_t i = 8; i > first; i--) {
        k = first + rules_below(r, i + 1 - first);
        keep = c->f[i];
        c->f[i] = c->f[k];
        c->f[k] = keep;
    }
}

void declare_make(declare_trial_t *x, rules_rng_t *r)
{
    make_consts(&x->e, r, false);
    make_consts(&x->b, r, true);
    make_nested(&x->n, r);
    make_component(&x->c, r);
    x->refusal[0] = '\0';
}
