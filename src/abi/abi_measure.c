/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_describe.h"

uint64_t abi_get_constants_at(const schema_t *s)
{
    uint64_t at = sizeof(bridge_description_t)
        + (uint64_t)s->field_count * sizeof(bridge_field_t);

    return ((at + 7) & ~7ull);
}

const char *abi_field_type(const schema_field_t *f)
{
    const declared_type_t *type = f->type;

    if (type)
        return (type->name);
    if (f->kind == SCHEMA_LIST)
        return (schema_given_name(f->item));
    return (nullptr);
}

uint64_t abi_measure_description(const declared_type_t *c)
{
    const schema_t *s = &c->s;
    const char *type;
    uint64_t size = abi_get_constants_at(s) + strlen(c->name) + c->desc_len;
    uint32_t i = 0;

    size += (uint64_t)s->constant_count * sizeof(bridge_constant_t);
    while (i < s->field_count) {
        type = abi_field_type(&s->fields[i]);
        size += strlen(s->fields[i].name);
        if (type)
            size += strlen(type);
        i++;
    }
    i = 0;
    while (i < s->constant_count) {
        size += strlen(s->constants[i].name);
        i++;
    }
    return (size);
}
