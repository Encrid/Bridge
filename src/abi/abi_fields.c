/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_declare.h"

static uint32_t walk_struct(const schema_field_t *f, uint32_t at,
    const field_walk_t *v)
{
    const declared_type_t *held = f->type;
    uint32_t n = 0;

    for (uint32_t i = 0; i < f->count && (n || !i); i++)
        n += abi_walk_fields(&held->s, at + i * held->size, v);
    return (n);
}

static uint32_t walk_items(const schema_field_t *f, uint32_t at,
    const field_walk_t *v)
{
    if (!(v->kinds >> f->kind & 1))
        return (0);
    for (uint32_t i = 0; v->found && i < f->count; i++)
        v->found(f, at + i * (uint32_t)sizeof(uint64_t), v->ctx);
    return (f->count);
}

uint32_t abi_walk_fields(const schema_t *s, uint32_t base,
    const field_walk_t *v)
{
    const schema_field_t *f;
    uint32_t n = 0;

    for (uint32_t k = 0; k < s->field_count; k++) {
        f = &s->fields[k];
        n += f->kind == SCHEMA_STRUCT ? walk_struct(f, base + f->offset, v)
            : walk_items(f, base + f->offset, v);
    }
    return (n);
}

uint32_t abi_count_in(const schema_t *s, uint32_t kinds)
{
    return (abi_walk_fields(s, 0, &(field_walk_t){ .kinds = kinds }));
}
