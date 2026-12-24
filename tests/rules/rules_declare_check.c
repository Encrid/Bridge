/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_declare.h"

static uint32_t get_kind(const declare_field_t *f)
{
    static const uint32_t KINDS[DECLARE_UNKNOWN] = { 0, BRIDGE_FIELD_STRUCT,
        BRIDGE_FIELD_ENUM, BRIDGE_FIELD_BITMASK };

    if (f->what == DECLARE_PRIM)
        return (BRIDGE_FIELD_INT8 + f->prim);
    return (KINDS[f->what]);
}

/* A description gives a count of 0 to a field that is no array. */
static uint32_t get_count(const declare_field_t *f)
{
    return (f->count > 1 ? f->count : 0);
}

/* Each field of pl:C is described of its kind, at its offset, of its count. */
static bool check_fields(plan_world_t *w, const declare_trial_t *x,
    rules_try_t *t)
{
    alignas(8) uint8_t room[2048];
    const bridge_description_t *d = (const void *)room;
    const bridge_field_t *f = (const void *)room;
    declare_laid_t l;
    char name[16];

    snprintf(name, sizeof(name), "pl:C%u", x->id);
    declare_lay(x, &x->c, &l);
    if (bridge_describe(w->h.w, name, 0, (bridge_buffer_t){ room,
        sizeof(room) }) <= 0 || d->field_count != x->c.n) {
        snprintf(t->why, sizeof(t->why), "%s has no %u fields", name, x->c.n);
        return (false);
    }
    f = (const bridge_field_t *)(room + d->fields);
    for (uint32_t i = 0; i < x->c.n && !t->why[0]; i++)
        if (f[i].offset != l.at[i] || f[i].count != get_count(&x->c.f[i])
            || f[i].kind != get_kind(&x->c.f[i]))
            snprintf(t->why, sizeof(t->why), "field %s of %s is of kind %u "
                "at %u, count %u, and the rule lays it out of kind %u at %u, "
                "count %u", x->c.f[i].name, name, f[i].kind, f[i].offset,
                f[i].count, get_kind(&x->c.f[i]), l.at[i],
                get_count(&x->c.f[i]));
    return (!t->why[0]);
}

/* The type of name has the constants of c, of their values. */
static bool check_consts(plan_world_t *w, const declare_consts_t *c,
    const char *name, rules_try_t *t)
{
    alignas(8) uint8_t room[2048];
    const bridge_description_t *d = (const void *)room;
    const bridge_constant_t *k;

    if (bridge_describe(w->h.w, name, 0, (bridge_buffer_t){ room,
        sizeof(room) }) <= 0 || d->constant_count != c->n) {
        snprintf(t->why, sizeof(t->why), "%s has no %u constants", name,
            c->n);
        return (false);
    }
    k = (const bridge_constant_t *)(room + d->constants);
    for (uint32_t i = 0; i < c->n && !t->why[0]; i++)
        if (k[i].value != c->values[i] || k[i].name_len != strlen(
            c->names[i]) || memcmp(room + k[i].name, c->names[i],
                k[i].name_len))
            snprintf(t->why, sizeof(t->why), "constant %u of %s is %lld, "
                "and the rule gives %s = %lld", i, name,
                (long long)k[i].value, c->names[i], (long long)c->values[i]);
    return (!t->why[0]);
}

/* A valid trial loaded: its types are described as the rule lays them out. */
bool declare_check(plan_world_t *w, const declare_trial_t *x, rules_try_t *t)
{
    char e[16];
    char b[16];

    snprintf(e, sizeof(e), "pl:E%u", x->id);
    snprintf(b, sizeof(b), "pl:B%u", x->id);
    return (check_fields(w, x, t) && check_consts(w, &x->e, e, t)
        && check_consts(w, &x->b, b, t));
}
