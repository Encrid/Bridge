/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "schema_reader.h"

static int add_field(schema_reader_t *r, schema_field_t *field)
{
    schema_t *out = r->out;

    field->name = schema_copy_text(r->word);
    if (!field->name)
        return (schema_refuse(r, "ran out of memory at '%s'"));
    out->fields[out->field_count] = *field;
    out->field_count++;
    return (0);
}

static int place_field(schema_reader_t *r, const schema_laid_t *laid)
{
    schema_t *out = r->out;
    schema_field_t *field = &out->fields[out->field_count - 1];
    uint64_t at = schema_get_place(out, laid->align);

    if (at + laid->size + 8 > UINT32_MAX)
        return (schema_refuse_field(r, "is more bytes than can be counted, "
            "at field '%s': a struct holds at most 4294967287 bytes",
            field->name));
    field->offset = (uint32_t)at;
    out->size = (uint32_t)(at + laid->size);
    if (laid->align > out->align)
        out->align = laid->align;
    return (0);
}

static int read_field(schema_reader_t *r)
{
    schema_laid_t laid = { .field = { .count = 1 } };

    if (schema_set_type(r, &laid) || schema_check_type(r, &laid, ""))
        return (1);
    schema_read_next(r);
    if (!schema_is_name(r))
        return (schema_refuse(r, "says '%s' where a field's name belongs"));
    laid.field.size = laid.size;
    if (add_field(r, &laid.field))
        return (1);
    schema_read_next(r);
    if (schema_is(r, "[") && laid.field.kind == SCHEMA_LIST)
        return (schema_refuse(r, "says '%s' after a list, which is no array"));
    if (schema_is(r, "[") && schema_read_length(r, &laid))
        return (1);
    if (!schema_is(r, ";"))
        return (schema_refuse(r, "says '%s' where a field ends"));
    return (place_field(r, &laid));
}

static int close_struct(schema_reader_t *r)
{
    schema_t *out = r->out;
    uint64_t size;

    if (!out->field_count)
        return (schema_refuse(r, "has no field"));
    size = ((uint64_t)out->size + out->align - 1) & ~((uint64_t)out->align - 1);
    if (size > UINT32_MAX - 8)
        return (schema_refuse(r, "is more bytes than can be counted, with "
            "the padding at its end: a struct holds at most 4294967287 bytes"));
    out->size = (uint32_t)size;
    return (0);
}

int schema_parse_struct(schema_reader_t *r)
{
    schema_t *out = r->out;
    int refused = 0;

    out->fields = schema_take_room(r, ';', sizeof(*out->fields));
    if (!out->fields)
        return (schema_refuse(r, "ran out of memory at '%s'"));
    schema_read_next(r);
    while (!refused && !schema_is(r, "}")) {
        refused = read_field(r);
        if (!refused)
            schema_read_next(r);
    }
    if (refused)
        return (1);
    return (close_struct(r));
}
