/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_relay.h"

/*
** The old pl:C had the field zz, or gr, which pl:C lacks now. The old name gr
** of the field fr does not count, since the old pl:C has fr too.
*/
void relay_spoil_drop(relay_trial_t *x, rules_rng_t *r)
{
    relay_struct_t *s = &x->old.c;
    uint32_t at = rules_below(r, s->n + 1);

    for (uint32_t i = s->n; i > at; i--)
        s->f[i] = s->f[i - 1];
    s->f[at] = (relay_field_t){ "zz", (uint8_t)rules_below(r, 10), 1,
        RELAY_PRIM };
    if (rules_below(r, 2))
        snprintf(s->f[at].name, sizeof(s->f[at].name), "gr");
    s->n++;
}

/* An old field of pl:C had another name, which no old name states. */
void relay_spoil_rename(relay_trial_t *x, rules_rng_t *r)
{
    relay_field_t *f = &x->old.c.f[relay_pick(&x->old.c, r, 1)];

    snprintf(f->name, sizeof(f->name), "q%u", rules_below(r, 10));
}

/* The old array of pl:C had more items. */
void relay_spoil_shorten(relay_trial_t *x, rules_rng_t *r)
{
    x->old.c.f[relay_pick(&x->old.c, r, 2)].count++;
}

/* The field fr of pl:C was gr, which its descriptor states. */
void relay_spoil_was(relay_trial_t *x, [[maybe_unused]] rules_rng_t *r)
{
    int at = relay_find(&x->old.c, "fr");

    if (at >= 0)
        snprintf(x->old.c.f[at].name, sizeof(x->old.c.f[at].name), "gr");
}

/* The list of the old pl:L had items of another type. */
void relay_spoil_list(relay_trial_t *x, rules_rng_t *r)
{
    const relay_field_t *is = &x->now.l;
    relay_field_t *was = &x->old.l;

    x->on_list = true;
    while (was->what == is->what && (was->what != RELAY_PRIM
        || was->prim == is->prim))
        relay_make_list(was, r);
}

void relay_shuffle(relay_field_t *f, uint32_t n, rules_rng_t *r)
{
    relay_field_t keep;
    uint32_t k;

    for (uint32_t i = n; i > 1; i--) {
        k = rules_below(r, i);
        keep = f[i - 1];
        f[i - 1] = f[k];
        f[k] = keep;
    }
}
