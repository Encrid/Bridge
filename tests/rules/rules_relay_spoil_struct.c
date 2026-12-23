/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_relay.h"

static void remove_field(relay_struct_t *s, uint32_t at)
{
    for (uint32_t i = at; i + 1 < s->n; i++)
        s->f[i] = s->f[i + 1];
    s->n--;
}

/* The old pl:C lacks a field that pl:C has now. */
void relay_spoil_add(relay_trial_t *x, rules_rng_t *r)
{
    remove_field(&x->old.c, relay_pick(&x->old.c, r, 0));
}

/* The old pl:N lacks a field that pl:N has now. */
void relay_spoil_nested(relay_trial_t *x, rules_rng_t *r)
{
    remove_field(&x->old.n, rules_below(r, x->old.n.n));
}

/* The old array of pl:C had fewer items. */
void relay_spoil_grow(relay_trial_t *x, rules_rng_t *r)
{
    x->old.c.f[relay_pick(&x->old.c, r, 2)].count--;
}

/* The old fields of pl:C were in another order. */
void relay_spoil_order(relay_trial_t *x, rules_rng_t *r)
{
    relay_struct_t *s = &x->old.c;
    uint32_t by = 1 + rules_below(r, s->n - 1);
    relay_field_t f[RELAY_FIELDS];

    for (uint32_t i = 0; i < s->n; i++)
        f[i] = s->f[i];
    for (uint32_t i = 0; i < s->n; i++)
        s->f[i] = f[(i + by) % s->n];
}

/* An old field of pl:C was of another number type. */
void relay_spoil_type(relay_trial_t *x, rules_rng_t *r)
{
    relay_field_t *f = &x->old.c.f[relay_pick(&x->old.c, r, 1)];

    f->prim = (uint8_t)((f->prim + 1 + rules_below(r, 9)) % 10);
}
