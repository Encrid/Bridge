/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "schema_reader.h"

uint64_t schema_get_place(const schema_t *out, uint32_t align)
{
    return (((uint64_t)out->size + align - 1) & ~((uint64_t)align - 1));
}

bool schema_get_count(const schema_reader_t *r, uint64_t *value, bool *over)
{
    char first = r->word[0];
    char *end;

    *value = 0;
    *over = r->cut;
    if (!(first >= '0' && first <= '9'))
        return (false);
    if (r->cut)
        return (true);
    errno = 0;
    *value = strtoull(r->word, &end, 0);
    *over = errno == ERANGE;
    return (!*end);
}

int schema_refuse_count(schema_reader_t *r, const char *field,
    const char *what)
{
    char text[256];

    snprintf(text, sizeof(text), "gives '%%s' as the %s of field '%s', "
        "where a number from 1 belongs%s", what, field, schema_is_name(r)
        ? ": a constexpr name is no macro" : "");
    return (schema_refuse(r, text));
}

static int close_length(schema_reader_t *r, const char *field)
{
    schema_read_next(r);
    if (!schema_is(r, "]"))
        return (schema_refuse_field(r, "says '%%s' where the length of field "
            "'%s' ends", field));
    schema_read_next(r);
    return (0);
}

int schema_read_length(schema_reader_t *r, schema_laid_t *laid)
{
    schema_field_t *field = &r->out->fields[r->out->field_count - 1];
    uint64_t at = schema_get_place(r->out, laid->align);
    uint64_t room = at + 8 > UINT32_MAX ? 0 : UINT32_MAX - 8 - at;
    uint64_t count;
    bool over;

    schema_read_next(r);
    if (!schema_get_count(r, &count, &over) || (!over && count < 1))
        return (schema_refuse_count(r, field->name, "length"));
    if (over || count > room / laid->size)
        return (schema_refuse_field(r, "is more bytes than can be counted, "
            "at field '%s' of '%%s' items: a struct holds at most 4294967287 "
            "bytes", field->name));
    field->count = (uint32_t)count;
    field->array = true;
    laid->size *= (uint32_t)count;
    return (close_length(r, field->name));
}
