/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "schema_test.h"

static const struct {
    const char *name;
    schema_named_t named;
} NAMED[] = {
    { "Vec2", { BRIDGE_STRUCT, 8, 4, nullptr } },
    { "Team", { BRIDGE_ENUM, 4, 4, nullptr } },
    { "Flags", { BRIDGE_BITMASK, 4, 4, nullptr } },
    { "Huge", { BRIDGE_STRUCT, 4096, 8, nullptr } },
    { "Empty", { BRIDGE_STRUCT, 0, 4, nullptr } },
    { "Crooked", { BRIDGE_STRUCT, 4, 0, nullptr } },
    { "Odd", { BRIDGE_STRUCT, 6, 3, nullptr } },
    { "Wide", { BRIDGE_STRUCT, 16, 16, nullptr } },
    { "Ragged", { BRIDGE_STRUCT, 6, 4, nullptr } }
};

bool schema_find_named([[maybe_unused]] void *ctx, const char *name,
    schema_named_t *named)
{
    for (size_t i = 0; i < sizeof(NAMED) / sizeof(NAMED[0]); i++) {
        if (!strcmp(name, NAMED[i].name)) {
            *named = NAMED[i].named;
            return (true);
        }
    }
    return (false);
}

int schema_say_failed(const char *text, const char *what)
{
    printf("FAIL: %s: %s\n", text, what);
    return (1);
}

static bool is_wanted(const schema_field_t *f, const want_field_t *want)
{
    return (!strcmp(f->name, want->name) && f->offset == want->offset
        && f->count == want->count && f->kind == want->kind);
}

int schema_check_struct(const want_struct_t *w)
{
    char why[160];
    schema_source_t source = { BRIDGE_STRUCT, w->text, schema_find_named,
        nullptr, why, sizeof(why) };
    schema_t s;
    int failed = 0;
    uint32_t i = 0;

    if (schema_parse(&source, &s))
        return (schema_say_failed(w->text, why));
    if (s.size != w->size || s.align != w->align || s.field_count != w->count)
        failed = schema_say_failed(w->text, "its size, alignment or field "
            "count");
    while (i < w->count && i < s.field_count) {
        if (!is_wanted(&s.fields[i], &w->want[i]))
            failed += schema_say_failed(w->text, w->want[i].name);
        i++;
    }
    schema_free(&s);
    return (failed);
}

int schema_check_constants(const want_constants_t *w)
{
    char why[160];
    schema_source_t source = { w->kind, w->text, schema_find_named, nullptr,
        why, sizeof(why) };
    schema_t s;
    int failed = 0;
    uint32_t i = 0;

    if (schema_parse(&source, &s))
        return (schema_say_failed(w->text, why));
    if (s.size != w->size || s.align != w->size
        || s.constant_count != w->count)
        failed = schema_say_failed(w->text, "its size or how many constants");
    while (i < w->count && i < s.constant_count) {
        if (s.constants[i].value != w->want[i])
            failed += schema_say_failed(w->text, s.constants[i].name);
        i++;
    }
    schema_free(&s);
    return (failed);
}
