/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"
#include "schema_reader.h"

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

static int skip_renames(schema_reader_t *r)
{
    while (r->word[0] && !schema_is(r, "}"))
        schema_read_next(r);
    if (!r->word[0])
        return (schema_refuse(r, "says '%s' where a rename ends"));
    schema_read_next(r);
    return (0);
}

int schema_parse_was(schema_reader_t *r)
{
    bool reads = BRIDGE_CUT(relay_old_renames);

    schema_read_next(r);
    if (!schema_is(r, "{"))
        return (schema_refuse(r, "says '%s' where its old names begin"));
    schema_read_next(r);
    if (r->source->old & !reads)
        return (skip_renames(r));
    while (!schema_is(r, "}"))
        if (read_rename(r))
            return (1);
    schema_read_next(r);
    return (0);
}
