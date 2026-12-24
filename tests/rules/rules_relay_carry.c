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
    for (uint32_t i = 0; i < x->old.n.n && !x->refusal[0]; i++) {
        k = relay_find(&x->now.n, x->old.n.f[i].name);
        snprintf(name, sizeof(name), "%s.%s", path, x->old.n.f[i].name);
        if (k < 0)
            relay_add_lost(x, name);
        else if (x->old.n.f[i].prim != x->now.n.f[k].prim)
            snprintf(x->refusal, RELAY_TEXT, "field '%s' is of another type "
                "than it was", name);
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
    char what[64];

    snprintf(path, sizeof(path), "pl:C.%s", f->name);
    snprintf(what, sizeof(what), "field '%s' of type 'pl:E'", path);
    if (k >= 0 && is_other_type(f, &x->now.c.f[k]))
        snprintf(x->refusal, RELAY_TEXT, "field '%s' is of another type "
            "than it was", path);
    if (k >= 0 && !x->refusal[0] && f->what == RELAY_ENUM)
        relay_check_enum(x, what);
    if (k < 0 || f->count > x->now.c.f[k].count)
        relay_add_lost(x, path);
    if (k >= 0 && f->what == RELAY_NESTED)
        carry_nested(x, was->at[i], is->at[k], path);
    else if (k >= 0)
        carry_items(x, i, (uint32_t)k, at);
}

/* What the head of the list of pl:L states against its 2 rooms. */
static void check_head(relay_trial_t *x)
{
    if (x->head.at || x->head.count > x->old.l.count)
        snprintf(x->refusal, RELAY_TEXT, "field 'pl:L.items' states %u items "
            "at %u, and a relay reads only the room of %u items in the value",
            x->head.count, x->head.at, x->old.l.count);
    else if (x->head.count > x->now.l.count)
        snprintf(x->refusal, RELAY_TEXT, "field 'pl:L.items' holds %u items, "
            "and its room is %u here: a relay drops no item", x->head.count,
            x->now.l.count);
}

/* Carries the head and the counted items of pl:L, and zeros after them. */
void relay_carry_list(relay_trial_t *x)
{
    const uint32_t from = sizeof(x->head);
    uint32_t size[2];
    uint32_t align;
    relay_laid_t l;

    relay_lay_list(&x->now, &l);
    x->size = l.size;
    relay_get_laid(&x->old, &x->old.l, &size[0], &align);
    relay_get_laid(&x->now, &x->now.l, &size[1], &align);
    if (is_other_type(&x->old.l, &x->now.l))
        snprintf(x->refusal, RELAY_TEXT, "field 'pl:L.items' is of another "
            "type than it was");
    else if (x->now.l.what == RELAY_ENUM)
        relay_check_enum(x, "field 'pl:L.items' of type 'pl:E'");
    if (!x->refusal[0])
        check_head(x);
    memcpy(x->want, &x->head, sizeof(x->head));
    for (uint32_t i = 0; i < x->head.count && !x->refusal[0]; i++)
        if (x->now.l.what == RELAY_NESTED)
            carry_nested(x, from + i * size[0], from + i * size[1],
                "pl:L.items");
        else
            memcpy(x->want + from + i * size[1], x->in + from + i * size[0],
                size[1]);
}
