/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_relay.h"

/*
** The trials of a type that another type holds. They relay pl:C, or pl:L if
** its items are of that type.
*/
static void pick_holder(relay_trial_t *x, rules_rng_t *r,
    enum relay_what what)
{
    x->on_enum = false;
    x->on_list = x->now.l.what == what && rules_below(r, 2);
    x->head = (bridge_items_t){ .count = rules_below(r,
        x->now.l.count + 1u) };
}

/* The save has no old description of pl:E. */
void relay_spoil_undescribed(relay_trial_t *x, rules_rng_t *r)
{
    pick_holder(x, r, RELAY_ENUM);
    x->undescribed = true;
}

/* The enum of a field changed, by each of the 4 ways of the enum alone. */
void relay_spoil_enum_field(relay_trial_t *x, rules_rng_t *r)
{
    static const relay_spoil_fn_t WAYS[4] = { relay_spoil_gain,
        relay_spoil_value, relay_spoil_remove, relay_spoil_widen };

    WAYS[rules_below(r, 4)](x, r);
    pick_holder(x, r, RELAY_ENUM);
}

/* A field of the old pl:N was of another number type. */
void relay_spoil_nested_type(relay_trial_t *x, rules_rng_t *r)
{
    relay_field_t *f = &x->old.n.f[rules_below(r, x->old.n.n)];

    f->prim = (uint8_t)((f->prim + 1 + rules_below(r, 9)) % 10);
    pick_holder(x, r, RELAY_NESTED);
}

/*
** The list of the old pl:L had another room. Its head states up to 1 item
** more than that room, and at times a place, which a save never has.
*/
void relay_spoil_list_room(relay_trial_t *x, rules_rng_t *r)
{
    x->on_list = true;
    x->old.l.count = (uint8_t)(1 + rules_below(r, 6));
    x->head = (bridge_items_t){ .count = rules_below(r,
        x->old.l.count + 2u) };
    if (rules_below(r, 4) == 0)
        x->head.at = 8 + rules_below(r, 64);
}
