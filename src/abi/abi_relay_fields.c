/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "abi_declare.h"
#include "bridge_cut.h"

static const schema_field_t *find_field(const relay_at_t *at,
    const char *name)
{
    const schema_field_t *found = schema_field_named(at->is, name);
    const schema_field_t *f;
    uint32_t k = 0;
    bool cut = BRIDGE_CUT(relay_old_name);

    while (!found && k < at->is->field_count) {
        f = &at->is->fields[k];
        if ((schema_was(f, name) && !schema_field_named(at->was, f->name))
            & !cut)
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
    bool cut = BRIDGE_CUT(relay_field_type);
    bool list = (old->kind == SCHEMA_LIST) & !BRIDGE_CUT(abi_relay_items);
    enum schema_kind kind = list ? old->item : old->kind;
    bool gone = !holds & !BRIDGE_CUT(relay_items_gone);

    if ((old->kind != new->kind
        || (held && (gone || strcmp(holds->name, held->name)))
        || (list && old->item != new->item)) & !cut)
        return (abi_refuse(l->m, "field '%s' is of another type than it was, "
            "and bytes of one type are not a value of another", at->path));
    if (kind != SCHEMA_ENUM && kind != SCHEMA_BITMASK)
        return (0);
    return (abi_check_held(l, at->path, held, holds));
}

int abi_relay_cells(relaying_t *l, const relay_at_t *at,
    const schema_field_t *old, const schema_field_t *new)
{
    const declared_type_t *held = old->type;
    const declared_type_t *holds = new->type;
    bool whole = BRIDGE_CUT(relay_nested_fields);
    bool on = BRIDGE_CUT(abi_relay_nested);
    uint32_t count = old->count < new->count ? old->count : new->count;
    relay_at_t inner = { held ? &held->s : nullptr, holds ? &holds->s
        : nullptr, 0, 0, at->path };

    if ((old->kind != SCHEMA_STRUCT || new->type == old->type) | whole) {
        abi_add_run(l, at->from + old->offset, at->to + new->offset,
            count * new->size);
        return (0);
    }
    for (uint32_t k = 0; k < count; k++) {
        inner.from = at->from + old->offset + k * held->size;
        inner.to = at->to + new->offset + k * holds->size;
        if ((abi_relay_fields(l, &inner) != 0) & !on)
            return (1);
    }
    return (0);
}

static int relay_field(relaying_t *l, const relay_at_t *at,
    const schema_field_t *old)
{
    const schema_field_t *new = find_field(at, old->name);
    bool flat = BRIDGE_CUT(abi_relay_items);
    bool quiet = BRIDGE_CUT(relay_lost_items);

    if (abi_check_relay_list(l, at->path, old, new))
        return (1);
    if (!new) {
        abi_say_lost(l, at->path);
        return (0);
    }
    if (check_type(l, at, old, new))
        return (1);
    if ((old->kind == SCHEMA_LIST && l->bytes) & !flat)
        return (abi_relay_list(l, at, old, new));
    if ((new->count < old->count) & !quiet)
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
