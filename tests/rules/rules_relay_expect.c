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

static void say_constants(relay_trial_t *x, const char *what)
{
    const relay_enum_t *was = &x->old.e;
    const relay_enum_t *is = &x->now.e;
    uint32_t k;

    for (uint32_t i = 0; i < was->n && !x->refusal[0]; i++) {
        k = 0;
        while (k < is->n && strcmp(is->names[k], was->names[i]))
            k++;
        if (k == is->n)
            snprintf(x->refusal, RELAY_TEXT, "%s has no constant '%s' here",
                what, was->names[i]);
        else if (is->values[k] != was->values[i])
            snprintf(x->refusal, RELAY_TEXT, "%s: its constant '%s' is %d "
                "here and was %d", what, was->names[i], is->values[k],
                was->values[i]);
    }
}

/*
** The rule of pl:E, alone or in a field: an old description of the same
** integer, with each old constant kept.
*/
void relay_check_enum(relay_trial_t *x, const char *what)
{
    const relay_prim_t *was = &RELAY_PRIMS[x->old.e.base];
    const relay_prim_t *is = &RELAY_PRIMS[x->now.e.base];

    if (x->undescribed)
        snprintf(x->refusal, RELAY_TEXT, "%s has no old description here",
            what);
    else if (x->old.e.bits != x->now.e.bits && x->on_enum)
        snprintf(x->refusal, RELAY_TEXT, "%s is a bitmask here and was an "
            "enum", what);
    else if (x->old.e.bits != x->now.e.bits)
        snprintf(x->refusal, RELAY_TEXT, "%.*s is of another type than it "
            "was", (int)(strstr(what, " of type") - what), what);
    else if (was->size != is->size)
        snprintf(x->refusal, RELAY_TEXT, "%s is an integer of %u bytes here "
            "and was one of %u", what, is->size, was->size);
    else if (was != is)
        snprintf(x->refusal, RELAY_TEXT, "%s is of the integer %s here and "
            "was of %s", what, is->name, was->name);
    else
        say_constants(x, what);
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
        relay_carry_list(x);
    if (x->on_enum) {
        x->size = RELAY_PRIMS[x->now.e.base].size;
        relay_check_enum(x, "type 'pl:E'");
        memcpy(x->want, x->in, x->size);
    }
    if (x->tag || x->on_list || x->on_enum)
        return;
    relay_lay(&x->old, &x->old.c, &was);
    relay_lay(&x->now, &x->now.c, &is);
    x->size = is.size;
    for (uint32_t i = 0; i < x->old.c.n && !x->refusal[0]; i++)
        relay_carry_field(x, i, &was, &is);
}
