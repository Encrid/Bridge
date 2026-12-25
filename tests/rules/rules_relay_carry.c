/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_relay.h"

/*
** The field of pl:C now that old field f goes to: the field of its name, or
** the field that states its old name, if the old layout has no field of the
** new name: docs/extern/bridge_schema.h.md, Renamed fields. Else -1.
*/
static int find_match(const relay_trial_t *x, const relay_field_t *f)
{
    int k = relay_find(&x->now.c, f->name);

    if (k < 0 && !strcmp(f->name, "gr") && relay_find(&x->old.c, "fr") < 0)
        k = relay_find(&x->now.c, "fr");
    return (k);
}

/* Carries the fields of the old pl:N at from into pl:N of now at to. */
static void carry_nested(relay_trial_t *x, uint32_t from, uint32_t to,
    const char *path)
{
    relay_laid_t was;
    relay_laid_t is;
    char name[64];
    int k;

    relay_lay(&x->old, &x->old.n, &was);
    relay_lay(&x->now, &x->now.n, &is);
    for (uint32_t i = 0; i < x->old.n.n; i++) {
        k = relay_find(&x->now.n, x->old.n.f[i].name);
        snprintf(name, sizeof(name), "%s.%s", path, x->old.n.f[i].name);
        if (k < 0)
            relay_add_lost(x, name);
        else
            memcpy(x->want + to + is.at[k], x->in + from + was.at[i],
                RELAY_PRIMS[x->now.n.f[k].prim].size);
    }
}

static bool is_other_type(const relay_field_t *was, const relay_field_t *is)
{
    return (was->what != is->what || (was->what == RELAY_PRIM
        && was->prim != is->prim));
}

/* Carries the items that both arrays hold: the old ones past them are lost. */
static void carry_items(relay_trial_t *x, uint32_t i, uint32_t k,
    const relay_laid_t *at)
{
    const relay_field_t *was = &x->old.c.f[i];
    const relay_field_t *is = &x->now.c.f[k];
    uint32_t count = was->count < is->count ? was->count : is->count;
    uint32_t size;
    uint32_t align;

    relay_get_laid(&x->now, is, &size, &align);
    memcpy(x->want + at[1].at[k], x->in + at[0].at[i], size * count);
}

/* Carries old field i of pl:C into pl:C of now, by the rule of bridge_relay. */
void relay_carry_field(relay_trial_t *x, uint32_t i, const relay_laid_t *was,
    const relay_laid_t *is)
{
    const relay_field_t *f = &x->old.c.f[i];
    int k = find_match(x, f);
    relay_laid_t at[2] = { *was, *is };
    char path[32];

    snprintf(path, sizeof(path), "pl:C.%s", f->name);
    if (k >= 0 && is_other_type(f, &x->now.c.f[k]))
        snprintf(x->refusal, RELAY_TEXT, "field '%s' is of another type "
            "than it was", path);
    if (k >= 0 && f->what == RELAY_ENUM && x->old.e.base != x->now.e.base)
        snprintf(x->refusal, RELAY_TEXT, "field '%s' of type 'pl:E' is of "
            "the integer %s here and was of %s", path,
            RELAY_PRIMS[x->now.e.base].name, RELAY_PRIMS[x->old.e.base].name);
    if (k < 0 || f->count > x->now.c.f[k].count)
        relay_add_lost(x, path);
    if (k >= 0 && f->what == RELAY_NESTED)
        carry_nested(x, was->at[i], is->at[k], path);
    else if (k >= 0)
        carry_items(x, i, (uint32_t)k, at);
}
