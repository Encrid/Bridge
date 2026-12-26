/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_relay.h"

/* The old enum lacks a constant that the enum of now has. */
void relay_spoil_gain(relay_trial_t *x, rules_rng_t *r)
{
    relay_enum_t *e = &x->old.e;
    uint32_t at = rules_below(r, e->n);

    for (uint32_t i = at; i + 1 < e->n; i++) {
        memcpy(e->names[i], e->names[i + 1], sizeof(e->names[i]));
        e->values[i] = e->values[i + 1];
    }
    e->n--;
}

/* An old constant had another value, which no constant has now. */
void relay_spoil_value(relay_trial_t *x, rules_rng_t *r)
{
    x->old.e.values[rules_below(r, x->old.e.n)] = 100;
}

/* The old enum had a constant that the enum of now lacks. */
void relay_spoil_remove(relay_trial_t *x, rules_rng_t *r)
{
    relay_enum_t *e = &x->old.e;

    memcpy(e->names[e->n], "KX", 3);
    e->values[e->n] = 90 + (int32_t)rules_below(r, 5);
    e->n++;
}

/* The old enum was an integer of 8 bits: the one of now is wider. */
void relay_spoil_widen(relay_trial_t *x, rules_rng_t *r)
{
    x->old.e.base = (uint8_t)(x->old.e.bits || rules_below(r, 2));
}

/*
** The old enum was the signed or the unsigned integer of the same width. An old
** bitmask was an enum. The trial relays pl:E, or pl:C, which has a field of it.
*/
void relay_spoil_sign(relay_trial_t *x, rules_rng_t *r)
{
    x->on_enum = rules_below(r, 2);
    if (x->old.e.bits)
        x->old.e.base = 5;
    else
        x->old.e.base ^= 1;
    x->old.e.bits = false;
}

/* The old pl:T was a struct: it is a tag now. */
void relay_spoil_tag(relay_trial_t *x, [[maybe_unused]] rules_rng_t *r)
{
    x->tag = true;
}
