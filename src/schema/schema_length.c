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

int schema_refuse_field(schema_reader_t *r, const char *what,
    const char *field)
{
    char text[256];

    snprintf(text, sizeof(text), what, field);
    return (schema_refuse(r, text));
}

static bool get_count(const schema_reader_t *r, uint64_t *value, bool *over)
{
    char first = r->word[0];
    char *end;

    if (r->cut || !(first >= '0' && first <= '9'))
        return (false);
    errno = 0;
    *value = strtoull(r->word, &end, 0);
    *over = errno == ERANGE;
    return (!*end);
}

static int refuse_length(schema_reader_t *r, const char *field, bool long_one)
{
    if (long_one)
        return (schema_refuse_field(r, "is more bytes than can be counted, "
            "at field '%s' of '%%s' items", field));
    return (schema_refuse_field(r, "gives '%%s' as the length of field '%s', "
        "where a number from 1 belongs: a constexpr name is no macro", field));
}

int schema_read_length(schema_reader_t *r, schema_laid_t *laid)
{
    schema_field_t *field = &r->out->fields[r->out->field_count - 1];
    uint64_t at = schema_get_place(r->out, laid->align);
    uint64_t room = at + 8 > UINT32_MAX ? 0 : UINT32_MAX - 8 - at;
    uint64_t count;
    bool over;

    schema_read_next(r);
    if (!get_count(r, &count, &over) || (!over && count < 1))
        return (refuse_length(r, field->name, false));
    if (over || count > room / laid->size)
        return (refuse_length(r, field->name, true));
    field->count = (uint32_t)count;
    field->array = true;
    laid->size *= (uint32_t)count;
    schema_read_next(r);
    if (!schema_is(r, "]"))
        return (schema_refuse(r, "says '%s' where an array's length ends"));
    schema_read_next(r);
    return (0);
}
