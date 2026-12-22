/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <inttypes.h>
#include <stdio.h>

#include "schema_reader.h"

int schema_refuse_field(schema_reader_t *r, const char *what,
    const char *field)
{
    char text[256];

    snprintf(text, sizeof(text), what, field);
    return (schema_refuse(r, text));
}

void schema_peek_name(const schema_reader_t *r, int skip, char *name,
    size_t size)
{
    schema_reader_t ahead = *r;

    for (int i = 0; i < skip; i++)
        schema_read_next(&ahead);
    snprintf(name, size, "%s", schema_is_name(&ahead) ? ahead.word : "?");
}

static bool say_fault(const schema_laid_t *laid, const char *field,
    char *text, size_t size)
{
    uint32_t align = laid->align;

    if (!laid->size) {
        snprintf(text, size, "says '%%s', a type of 0 bytes, at field '%s'",
            field);
        return (true);
    }
    if (!align || align > 8 || (align & (align - 1))) {
        snprintf(text, size, "says '%%s', a type whose alignment %" PRIu32
            " is no power of 2 from 1 to 8, at field '%s'", align, field);
        return (true);
    }
    if (laid->size % align) {
        snprintf(text, size, "says '%%s', a type of %" PRIu32 " bytes, which"
            " is no multiple of its alignment %" PRIu32 ", at field '%s'",
            laid->size, align, field);
        return (true);
    }
    return (false);
}

int schema_check_type(schema_reader_t *r, const schema_laid_t *laid,
    int skip)
{
    char field[64];
    char text[256];

    schema_peek_name(r, skip, field, sizeof(field));
    if (!say_fault(laid, field, text, sizeof(text)))
        return (0);
    return (schema_refuse(r, text));
}
