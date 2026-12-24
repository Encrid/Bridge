/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_declare.h"

static void get_laid(const declare_trial_t *x, const declare_field_t *f,
    uint32_t *size, uint32_t *align)
{
    declare_laid_t n;

    *size = RELAY_PRIMS[f->prim].size;
    if (f->what == DECLARE_ENUM || f->what == DECLARE_BITS)
        *size = f->what == DECLARE_ENUM ? x->e.size : x->b.size;
    *align = *size;
    if (f->what == DECLARE_LIST) {
        *align = *size > 4 ? *size : 4;
        *size = (8 + f->count * *size + *align - 1) / *align * *align;
    }
    if (f->what == DECLARE_TEXT || f->what == DECLARE_REF)
        *size = 8;
    if (f->what == DECLARE_TEXT || f->what == DECLARE_REF)
        *align = f->what == DECLARE_TEXT ? 4 : 8;
    if (f->what != DECLARE_NESTED)
        return;
    declare_lay(x, &x->n, &n);
    *size = n.size;
    *align = n.align;
}

/* Lays struct s out as C does: each field at a multiple of its alignment. */
void declare_lay(const declare_trial_t *x, const declare_struct_t *s,
    declare_laid_t *l)
{
    uint32_t size;
    uint32_t align;
    uint32_t at = 0;

    l->align = 1;
    for (uint32_t i = 0; i < s->n; i++) {
        get_laid(x, &s->f[i], &size, &align);
        at = (at + align - 1) / align * align;
        l->at[i] = at;
        at += size * (s->f[i].what == DECLARE_LIST ? 1 : s->f[i].count);
        l->align = align > l->align ? align : l->align;
    }
    l->size = (at + l->align - 1) / l->align * l->align;
}

/* The name that a field of x has in its descriptor. */
static void name_type(const declare_trial_t *x, const declare_field_t *f,
    char *type, size_t room)
{
    static const char *const LETTERS[4] = { "", "N", "E", "B" };
    static const char *const REFS[3] = { "bridge_ref_keep_t",
        "bridge_ref_clear_t", "bridge_ref_cascade_t" };

    if (f->what == DECLARE_PRIM || f->what == DECLARE_LIST)
        snprintf(type, room, "%s", RELAY_PRIMS[f->prim].name);
    else if (f->what == DECLARE_TEXT)
        snprintf(type, room, "bridge_text_t");
    else if (f->what == DECLARE_REF)
        snprintf(type, room, "%s", REFS[f->prim]);
    else if (f->what == DECLARE_UNKNOWN)
        snprintf(type, room, "Zq");
    else
        snprintf(type, room, "%s%u", LETTERS[f->what], x->id);
}

static size_t write_field(const declare_trial_t *x, const declare_field_t *f,
    char *out, size_t room)
{
    char type[24];
    int said;

    name_type(x, f, type, sizeof(type));
    if (f->what == DECLARE_LIST)
        said = snprintf(out, room, "struct { bridge_items_t head; %s "
            "items[%u]; } %s; ", type, f->count, f->name);
    else if (f->count > 1)
        said = snprintf(out, room, "%s %s[%u]; ", type, f->name, f->count);
    else
        said = snprintf(out, room, "%s %s; ", type, f->name);
    return (said > 0 && (size_t)said < room ? (size_t)said : 0);
}

/* The descriptor of s, as BRIDGE_SCHEMA_STRUCT_DESC writes it. */
void declare_write_struct(const declare_trial_t *x, const declare_struct_t *s,
    char *out, size_t room)
{
    size_t used = 2;

    snprintf(out, room, "{ ");
    for (uint32_t i = 0; i < s->n && used < room; i++)
        used += write_field(x, &s->f[i], out + used, room - used);
    snprintf(out + used, room - used, "}");
}

/* The descriptor of c, as BRIDGE_SCHEMA_ENUM_DESC writes it. */
void declare_write_consts(const declare_consts_t *c, char *out, size_t room)
{
    int used = snprintf(out, room, "%s {", c->base);

    for (uint32_t i = 0; i < c->n && used > 0 && (size_t)used < room; i++)
        used += snprintf(out + used, room - (size_t)used, "%s %s = %lld",
            i ? "," : "", c->names[i], (long long)c->values[i]);
    if (used > 0 && (size_t)used < room)
        snprintf(out + used, room - (size_t)used, " }");
}
