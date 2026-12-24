/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_relay.h"

const char *const RELAY_KIND_NAMES[RELAY_KINDS] = { "enum-gains",
    "enum-value", "enum-removes", "enum-widens", "field-added",
    "nested-gains", "array-grows", "order", "field-type", "struct-to-tag",
    "field-removed", "renamed-no-old-name", "array-shortens",
    "renamed-with-old-name", "enum-signs", "list-items",
    "undescribed", "enum-field", "nested-type", "list-room" };

static const relay_spoil_fn_t SPOILS[RELAY_KINDS] = { relay_spoil_gain,
    relay_spoil_value, relay_spoil_remove, relay_spoil_widen,
    relay_spoil_add, relay_spoil_nested, relay_spoil_grow, relay_spoil_order,
    relay_spoil_type, relay_spoil_tag, relay_spoil_drop, relay_spoil_rename,
    relay_spoil_shorten, relay_spoil_was,
    relay_spoil_sign, relay_spoil_list, relay_spoil_undescribed,
    relay_spoil_enum_field, relay_spoil_nested_type,
    relay_spoil_list_room };

/* The place of the field of a name in s, or -1. */
int relay_find(const relay_struct_t *s, const char *name)
{
    for (uint32_t i = 0; i < s->n; i++)
        if (!strcmp(s->f[i].name, name))
            return ((int)i);
    return (-1);
}

static bool is_wanted(const relay_field_t *f, uint32_t want)
{
    if (want == 1)
        return (f->what == RELAY_PRIM && f->count == 1
            && strcmp(f->name, "fr"));
    if (want == 2)
        return (f->what == RELAY_PRIM && f->count > 1);
    return (true);
}

/*
** A random field of s: of any kind for want 0, a number that is no array
** and not fr for 1, an array for 2. Each struct of the rule has each.
*/
uint32_t relay_pick(const relay_struct_t *s, rules_rng_t *r, uint32_t want)
{
    uint32_t at = rules_below(r, s->n);

    for (uint32_t i = 0; i < s->n; i++)
        if (is_wanted(&s->f[(at + i) % s->n], want))
            return ((at + i) % s->n);
    return (at);
}

/* Makes the old layout of trial x: the layout of now, then 1 change. */
void relay_spoil(relay_trial_t *x, rules_rng_t *r)
{
    x->old = x->now;
    x->old.c.renames = false;
    x->tag = false;
    x->on_enum = x->kind < 4;
    x->on_list = false;
    x->undescribed = false;
    x->head = (bridge_items_t){};
    SPOILS[x->kind](x, r);
}
