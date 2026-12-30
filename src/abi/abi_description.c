/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_describe.h"
#include "bridge_cut.h"

static uint32_t put_text(describing_t *d, const char *text, uint32_t len)
{
    uint32_t at = d->text;

    if (len)
        memcpy(d->base + at, text, len);
    d->text += len;
    return (at);
}

static void write_fields(describing_t *d, uint8_t *row)
{
    const schema_t *s = &d->c->s;
    const schema_field_t *f;
    const char *type;
    bridge_field_t field;

    for (uint32_t i = 0; i < s->field_count; i++) {
        f = &s->fields[i];
        type = abi_field_type(f);
        field = (bridge_field_t){ .name_len = (uint32_t)strlen(f->name),
            .offset = f->offset, .count = f->array ? f->count : f->room,
            .kind = (enum bridge_field_kind)f->kind };
        field.name = put_text(d, f->name, field.name_len);
        if (type) {
            field.type_len = (uint32_t)strlen(type);
            field.type = put_text(d, type, field.type_len);
        }
        memcpy(row + (size_t)i * sizeof(field), &field, sizeof(field));
    }
}

static void write_constants(describing_t *d, uint8_t *row)
{
    const schema_t *s = &d->c->s;
    const schema_constant_t *k;
    bridge_constant_t constant;

    for (uint32_t i = 0; i < s->constant_count; i++) {
        k = &s->constants[i];
        constant = (bridge_constant_t){ .value = k->value,
            .name_len = (uint32_t)strlen(k->name) };
        constant.name = put_text(d, k->name, constant.name_len);
        memcpy(row + (size_t)i * sizeof(constant), &constant,
            sizeof(constant));
    }
}

void abi_write_description(describing_t *d)
{
    const declared_type_t *c = d->c;
    uint8_t *to = d->base + d->l.out;
    bridge_description_t h = { .fields = d->l.out + (uint32_t)sizeof(h),
        .field_count = c->s.field_count, .constants = d->constants,
        .constant_count = c->s.constant_count, .on_clone = c->on_clone };
    bridge_declared_t *dc = &h.declaration;

    d->text = d->constants
        + c->s.constant_count * (uint32_t)sizeof(bridge_constant_t);
    *dc = (bridge_declared_t){ .struct_size = sizeof(h),
        .name_len = (uint32_t)strlen(c->name),
        .kind = BRIDGE_CUT(described_plain) ? BRIDGE_STRUCT : c->kind,
        .size = c->size, .align = c->align,
        .desc_len = c->desc_len, .storage = c->storage,
        .on_destroy = c->on_destroy };
    dc->name = put_text(d, c->name, dc->name_len);
    dc->desc = put_text(d, c->desc, c->desc_len);
    memcpy(to, &h, sizeof(h));
    write_fields(d, to + sizeof(h));
    write_constants(d, d->base + d->constants);
}
