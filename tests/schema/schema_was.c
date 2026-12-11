/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "schema_test.h"

static const char SCHEMA_RENAMED[] =
    "{ float x; float y; } was { x ex old_x; y why; }";

static bool reads_old_names(const schema_t *s)
{
    const schema_field_t *x = &s->fields[0];
    const schema_field_t *y = &s->fields[1];

    return (schema_was(x, "ex") && schema_was(x, "old_x")
        && schema_was(y, "why") && !schema_was(x, "why")
        && !schema_was(y, "y") && schema_field_named(s, "y") == y
        && !schema_field_named(s, "ex"));
}

int schema_run_was(void)
{
    char why[160] = "";
    schema_source_t source = { BRIDGE_STRUCT, SCHEMA_RENAMED,
        schema_find_named, nullptr, why, sizeof(why) };
    schema_t s;
    bool read;

    if (schema_parse(&source, &s)) {
        printf("%s: its descriptor %s\n", SCHEMA_RENAMED, why);
        return (1);
    }
    read = reads_old_names(&s);
    schema_free(&s);
    if (!read)
        return (schema_say_failed(SCHEMA_RENAMED, "lost an old name"));
    printf("%s: each old name read\n", SCHEMA_RENAMED);
    return (0);
}
