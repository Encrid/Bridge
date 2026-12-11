/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "schema_reader.h"

bool schema_was(const schema_field_t *field, const char *name)
{
    const char *at = field->was;

    while (at && *at) {
        if (!strcmp(at, name))
            return (true);
        at += strlen(at) + 1;
    }
    return (false);
}

schema_field_t *schema_field_named(const schema_t *s, const char *name)
{
    uint32_t k = 0;

    while (k < s->field_count && strcmp(s->fields[k].name, name))
        k++;
    return (k < s->field_count ? &s->fields[k] : nullptr);
}

static int add_old(schema_reader_t *r, schema_field_t *field)
{
    size_t had = 0;
    size_t n = strlen(r->word) + 1;
    char *grown;

    if (schema_field_named(r->out, r->word))
        return (schema_refuse(r, "names '%s' as an old name, and a field "
            "has that name now"));
    for (uint32_t k = 0; k < r->out->field_count; k++)
        if (schema_was(&r->out->fields[k], r->word))
            return (schema_refuse(r, "names '%s' as the old name of two "
                "fields"));
    while (field->was && field->was[had])
        had += strlen(field->was + had) + 1;
    grown = realloc(field->was, had + n + 1);
    if (!grown)
        return (schema_refuse(r, "ran out of memory at '%s'"));
    memcpy(grown + had, r->word, n);
    grown[had + n] = 0;
    field->was = grown;
    return (0);
}

static int read_rename(schema_reader_t *r)
{
    schema_field_t *field = nullptr;

    if (schema_is_name(r))
        field = schema_field_named(r->out, r->word);
    if (!field)
        return (schema_refuse(r, "renames '%s', which is no field"));
    schema_read_next(r);
    if (!schema_is_name(r))
        return (schema_refuse(r, "says '%s' where an old name belongs"));
    while (schema_is_name(r)) {
        if (add_old(r, field))
            return (1);
        schema_read_next(r);
    }
    if (!schema_is(r, ";"))
        return (schema_refuse(r, "says '%s' where a rename ends"));
    schema_read_next(r);
    return (0);
}

int schema_parse_was(schema_reader_t *r)
{
    schema_read_next(r);
    if (!schema_is(r, "{"))
        return (schema_refuse(r, "says '%s' where its old names begin"));
    schema_read_next(r);
    while (!schema_is(r, "}"))
        if (read_rename(r))
            return (1);
    schema_read_next(r);
    return (0);
}
