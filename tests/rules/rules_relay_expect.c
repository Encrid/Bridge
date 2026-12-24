/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_relay.h"

void relay_add_lost(relay_trial_t *x, const char *path)
{
    size_t used = strlen(x->lost);

    snprintf(x->lost + used, sizeof(x->lost) - used, "%s'%s'", used ? ", "
        : "", path);
}

static void say_constants(relay_trial_t *x, const relay_enum_t *was,
    const relay_enum_t *is)
{
    uint32_t k;

    for (uint32_t i = 0; i < was->n && !x->refusal[0]; i++) {
        k = 0;
        while (k < is->n && strcmp(is->names[k], was->names[i]))
            k++;
        if (k == is->n)
            snprintf(x->refusal, RELAY_TEXT, "type 'pl:E' has no constant "
                "'%s' here", was->names[i]);
        else if (is->values[k] != was->values[i])
            snprintf(x->refusal, RELAY_TEXT, "type 'pl:E': its constant '%s' "
                "is %d here and was %d", was->names[i], is->values[k],
                was->values[i]);
    }
}

/* The rule of an enum: the same integer, and each old constant kept. */
static void expect_enum(relay_trial_t *x, const relay_enum_t *was,
    const relay_enum_t *is)
{
    uint32_t old = RELAY_PRIMS[was->base].size;

    x->size = RELAY_PRIMS[is->base].size;
    if (old != x->size)
        snprintf(x->refusal, RELAY_TEXT, "type 'pl:E' is an integer of %u "
            "bytes here and was one of %u", x->size, old);
    else if (was->base != is->base)
        snprintf(x->refusal, RELAY_TEXT, "type 'pl:E' is of the integer %s "
            "here and was of %s", RELAY_PRIMS[is->base].name,
            RELAY_PRIMS[was->base].name);
    else
        say_constants(x, was, is);
    memcpy(x->want, x->in, x->size);
}

/* What bridge_relay gives for trial x: a refusal, or a value and losses. */
void relay_expect(relay_trial_t *x)
{
    relay_laid_t was;
    relay_laid_t is;

    x->refusal[0] = '\0';
    x->lost[0] = '\0';
    memset(x->want, 0, sizeof(x->want));
    if (x->tag)
        snprintf(x->refusal, RELAY_TEXT, "type 'pl:T' is a tag here and "
            "was a struct");
    if (x->on_list)
        snprintf(x->refusal, RELAY_TEXT, "field 'pl:L.items' is of another "
            "type than it was");
    if (x->tag || x->on_list || x->on_enum) {
        if (x->on_enum)
            expect_enum(x, &x->old.e, &x->now.e);
        return;
    }
    relay_lay(&x->old, &x->old.c, &was);
    relay_lay(&x->now, &x->now.c, &is);
    x->size = is.size;
    for (uint32_t i = 0; i < x->old.c.n && !x->refusal[0]; i++)
        relay_carry_field(x, i, &was, &is);
}
