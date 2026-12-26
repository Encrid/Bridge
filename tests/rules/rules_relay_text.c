/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_relay.h"

/* The size and the alignment of one item of field f, as C lays it out. */
void relay_get_laid(const relay_types_t *t, const relay_field_t *f,
    uint32_t *size, uint32_t *align)
{
    relay_laid_t n;

    if (f->what == RELAY_NESTED) {
        relay_lay(t, &t->n, &n);
        *size = n.size;
        *align = n.align;
        return;
    }
    *size = RELAY_PRIMS[f->what == RELAY_ENUM ? t->e.base : f->prim].size;
    *align = *size;
}

/* Lays struct s out as C does: each field at a multiple of its alignment. */
void relay_lay(const relay_types_t *t, const relay_struct_t *s,
    relay_laid_t *l)
{
    uint32_t size;
    uint32_t align;
    uint32_t at = 0;

    l->align = 1;
    for (uint32_t i = 0; i < s->n; i++) {
        relay_get_laid(t, &s->f[i], &size, &align);
        at = (at + align - 1) / align * align;
        l->at[i] = at;
        at += size * s->f[i].count;
        l->align = align > l->align ? align : l->align;
    }
    l->size = (at + l->align - 1) / l->align * l->align;
}

static size_t write_field(const relay_field_t *f, char *out, size_t room)
{
    const char *type = RELAY_PRIMS[f->prim].name;
    int said;

    if (f->what != RELAY_PRIM)
        type = f->what == RELAY_NESTED ? "N" : "E";
    if (f->count > 1)
        said = snprintf(out, room, "%s %s[%u]; ", type, f->name, f->count);
    else
        said = snprintf(out, room, "%s %s; ", type, f->name);
    return (said > 0 && (size_t)said < room ? (size_t)said : 0);
}

/* Lays pl:L out as C does: the head of the list, then its items. */
void relay_lay_list(const relay_types_t *t, relay_laid_t *l)
{
    uint32_t size;
    uint32_t align;

    relay_get_laid(t, &t->l, &size, &align);
    l->align = align > 4 ? align : 4;
    l->size = (8 + size * t->l.count + l->align - 1) / l->align * l->align;
}

/* The descriptor of pl:L, a list that its value keeps. */
void relay_write_list(const relay_field_t *f, char *out, size_t room)
{
    const char *type = f->what == RELAY_NESTED ? "N" : f->what == RELAY_ENUM
        ? "E" : RELAY_PRIMS[f->prim].name;

    snprintf(out, room, "{ struct { bridge_items_t head; %s items[%u]; } "
        "items; }", type, f->count);
}

/* The descriptor of s, as BRIDGE_SCHEMA_STRUCT_DESC_WAS writes it. */
void relay_write_struct(const relay_struct_t *s, char *out, size_t room)
{
    static const char *const WAS[4] = { "", " was { fr gr; }",
        " was { fr ho gr; }", " was { fr gr ho; }" };
    size_t used = 2;

    snprintf(out, room, "{ ");
    for (uint32_t i = 0; i < s->n && used < room; i++)
        used += write_field(&s->f[i], out + used, room - used);
    snprintf(out + used, room - used, "}%s", WAS[s->renames]);
}

/* The descriptor of e, as BRIDGE_SCHEMA_ENUM_DESC writes it. */
void relay_write_enum(const relay_enum_t *e, char *out, size_t room)
{
    int used = snprintf(out, room, "%s {", RELAY_PRIMS[e->base].name);

    for (uint32_t i = 0; i < e->n && used > 0 && (size_t)used < room; i++)
        used += snprintf(out + used, room - (size_t)used, "%s %s = %d",
            i ? "," : "", e->names[i], e->values[i]);
    if (used > 0 && (size_t)used < room)
        snprintf(out + used, room - (size_t)used, " }");
}
