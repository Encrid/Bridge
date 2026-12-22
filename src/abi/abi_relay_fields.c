/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "abi_declare.h"

#ifdef BRIDGE_CUT_LIST_ITEMS
constexpr bool ITEMS = false;
#else
constexpr bool ITEMS = true;
#endif
#ifdef BRIDGE_CUT_NESTED_STOP
constexpr bool STOPS = false;
#else
constexpr bool STOPS = true;
#endif

static const schema_field_t *find_field(const relay_at_t *at,
    const char *name)
{
    const schema_field_t *found = schema_field_named(at->is, name);
    const schema_field_t *f;
    uint32_t k = 0;

    while (!found && k < at->is->field_count) {
        f = &at->is->fields[k];
        if (schema_was(f, name) && !schema_field_named(at->was, f->name))
            found = f;
        k++;
    }
    return (found);
}

static int check_type(relaying_t *l, const relay_at_t *at,
    const schema_field_t *old, const schema_field_t *new)
{
    const declared_type_t *held = old->type;
    const declared_type_t *holds = new->type;
    enum schema_kind kind = old->kind == SCHEMA_LIST && ITEMS ? old->item
        : old->kind;
    char what[320];

    if (old->kind != new->kind || (held && strcmp(holds->name, held->name))
        || (ITEMS && old->kind == SCHEMA_LIST && old->item != new->item))
        return (abi_refuse(l->m, "field '%s' is of another type than it was, "
            "and bytes of one type are not a value of another", at->path));
    if ((kind != SCHEMA_ENUM && kind != SCHEMA_BITMASK) || held == holds)
        return (0);
    snprintf(what, sizeof(what), "field '%s' of type '%s'", at->path,
        held->name);
    return (abi_check_constants(l->m, what, held, &holds->s));
}

int abi_relay_cells(relaying_t *l, const relay_at_t *at,
    const schema_field_t *old, const schema_field_t *new)
{
    const declared_type_t *held = old->type;
    const declared_type_t *holds = new->type;
    uint32_t count = old->count < new->count ? old->count : new->count;
    relay_at_t inner = { held ? &held->s : nullptr, holds ? &holds->s
        : nullptr, 0, 0, at->path };
    uint32_t k = 0;

    if (old->kind != SCHEMA_STRUCT || new->type == old->type) {
        abi_add_run(l, at->from + old->offset, at->to + new->offset,
            count * new->size);
        return (0);
    }
    while (k < count) {
        inner.from = at->from + old->offset + k * held->size;
        inner.to = at->to + new->offset + k * holds->size;
        if (abi_relay_fields(l, &inner) && STOPS)
            return (1);
        k++;
    }
    return (0);
}

static int relay_field(relaying_t *l, const relay_at_t *at,
    const schema_field_t *old)
{
    const schema_field_t *new = find_field(at, old->name);

    if (abi_check_relay_list(l, at->path, old, new))
        return (1);
    if (!new) {
        abi_say_lost(l, at->path);
        return (0);
    }
    if (check_type(l, at, old, new))
        return (1);
    if (ITEMS && old->kind == SCHEMA_LIST && l->bytes)
        return (abi_relay_list(l, at, old, new));
    if (new->count < old->count)
        abi_say_lost(l, at->path);
    return (abi_relay_cells(l, at, old, new));
}

int abi_relay_fields(relaying_t *l, const relay_at_t *at)
{
    relay_at_t field = *at;
    char name[200];
    uint32_t i = 0;

    field.path = name;
    while (i < at->was->field_count) {
        snprintf(name, sizeof(name), "%s.%s", at->path,
            at->was->fields[i].name);
        if (relay_field(l, &field, &at->was->fields[i]))
            return (1);
        i++;
    }
    return (0);
}
