/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_declare.h"

const char *const DECLARE_FAULT_NAMES[DECLARE_FAULTS] = { "valid",
    "size-not-of-the-descriptor", "alignment-not-of-the-descriptor",
    "field-of-an-undeclared-type", "enum-of-no-integer",
    "bitmask-of-a-signed-integer" };

/* The size or the alignment that pl:C states is not what C lays out. */
static void spoil_layout(declare_trial_t *x)
{
    declare_laid_t l;

    declare_lay(x, &x->c, &l);
    x->size = x->fault == 1 ? l.size + 8 : l.size;
    x->align = x->fault == 2 ? l.align / 2 : l.align;
    if (x->fault == 1 || x->fault == 2)
        snprintf(x->refusal, sizeof(x->refusal), "type 'pl:C%u' is %u bytes "
            "aligned to %u in the module and %u aligned to %u by its "
            "descriptor", x->id, x->size, x->align, l.size, l.align);
}

static void spoil_field(declare_trial_t *x)
{
    for (uint32_t i = 0; i < x->c.n; i++)
        if (x->c.f[i].name[0] == 'g')
            x->c.f[i].what = DECLARE_UNKNOWN;
    snprintf(x->refusal, sizeof(x->refusal), "type 'pl:C%u': its descriptor "
        "says 'Zq', which is neither a type a field can be nor one its "
        "namespace has declared", x->id);
}

static void spoil_base(declare_trial_t *x, rules_rng_t *r)
{
    static const char *const NOT_ENUM[5] = { "float", "double", "bool",
        "char", "int64_t" };
    static const char *const SIGNED[3] = { "int8_t", "int16_t", "int32_t" };

    if (x->fault == 4) {
        x->e.base = NOT_ENUM[rules_below(r, 5)];
        snprintf(x->refusal, sizeof(x->refusal), "type 'pl:E%u': its "
            "descriptor begins with '%s' and not with the integer it is",
            x->id, x->e.base);
        return;
    }
    x->b.base = SIGNED[rules_below(r, 3)];
    snprintf(x->refusal, sizeof(x->refusal), "type 'pl:B%u': its descriptor "
        "begins with '%s', and a bitmask is an unsigned integer", x->id,
        x->b.base);
}

/* Puts the fault of the trial in it, and the text of its refusal. */
void declare_spoil(declare_trial_t *x, rules_rng_t *r)
{
    x->refusal[0] = '\0';
    if (x->fault == 3)
        spoil_field(x);
    else if (x->fault >= 4)
        spoil_base(x, r);
    spoil_layout(x);
}
