/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "schema_test.h"

static const want_refusal_t SCHEMA_REFUSALS[] = {
    { BRIDGE_STRUCT, "{ unsigned x; }", "'unsigned'" },
    { BRIDGE_STRUCT, "{ _Bool b; }", "'_Bool'" },
    { BRIDGE_STRUCT, "{ ecs_entity_t e; }", "'ecs_entity_t'" },
    { BRIDGE_STRUCT, "{ const float x; }", "'const'" },
    { BRIDGE_STRUCT, "{ Nope n; }", "'Nope'" },
    { BRIDGE_STRUCT, "{ float *p; }", "'*'" },
    { BRIDGE_STRUCT, "{ char* s; }", "'*'" },
    { BRIDGE_STRUCT, "{ float x, y; }", "','" },
    { BRIDGE_STRUCT, "{ float m[2][2]; }", "'['" },
    { BRIDGE_STRUCT, "{ float x[0]; }", "'0'" },
    { BRIDGE_STRUCT, "{ float x[]; }", "']'" },
    { BRIDGE_STRUCT, "{ float x[n]; }", "'n'" },
    { BRIDGE_STRUCT, "{ float; }", "';'" },
    { BRIDGE_STRUCT, "{ float 9x; }", "'9x'" },
    { BRIDGE_STRUCT, "{ float x }", "'}'" },
    { BRIDGE_STRUCT, "{ }", "no field" },
    { BRIDGE_STRUCT, "float x;", "'float'" },
    { BRIDGE_STRUCT, "{ float x; } junk", "'junk'" },
    { BRIDGE_STRUCT, "{ float x;", "the end of it" },
    { BRIDGE_STRUCT, "{ float a_name_that_goes_on_for_longer_than_any_field_"
        "of_a_struct_is_called; }", "'a_name" },
    { BRIDGE_ENUM, "int32_t { }", "no constant" },
    { BRIDGE_ENUM, "int32_t { A = }", "'}'" },
    { BRIDGE_ENUM, "int32_t { A B }", "'B'" },
    { BRIDGE_ENUM, "int32_t { A = 1 << 2 }", "'<'" },
    { BRIDGE_ENUM, "int32_t { A = 4294967296 }", "'4294967296'" },
    { BRIDGE_BITMASK, "uint32_t { A }", "'}'" },
    { BRIDGE_BITMASK, "uint32_t { A = -1 }", "'-1'" },
    { BRIDGE_ENUM, "{ A }", "'{'" },
    { BRIDGE_ENUM, "float { A }", "'float'" },
    { BRIDGE_ENUM, "int64_t { A }", "'int64_t'" },
    { BRIDGE_ENUM, "uint64_t { A }", "'uint64_t'" },
    { BRIDGE_BITMASK, "int8_t { A = 1 }", "'int8_t'" },
    { BRIDGE_ENUM, "int8_t { A = 128 }", "'128'" },
    { BRIDGE_ENUM, "int16_t { A = 32768 }", "'32768'" },
    { BRIDGE_ENUM, "uint8_t { A = -1 }", "'-1'" },
    { BRIDGE_ENUM, "uint8_t { A = 255, B }", "'}'" },
    { BRIDGE_BITMASK, "uint8_t { A = 256 }", "'256'" },
    { BRIDGE_ENUM, "int32_t { 9 }", "'9'" },
    { BRIDGE_ENUM, "int32_t A }", "'A'" },
    { BRIDGE_STRUCT, "{ float x[2; }", "';'" },
    { BRIDGE_STRUCT, "{ uint64_t a[400000000]; uint64_t b[400000000]; }",
        "more bytes" },
    { BRIDGE_STRUCT, "{ char a[4294967287]; double b; }", "more bytes" },
    { BRIDGE_STRUCT, "{ char a[4294967287]; double b[2]; }", "at field 'b' "
        "of '2' items" },
    { BRIDGE_STRUCT, "{ Crooked c; }", "'Crooked', a type whose alignment 0 "
        "is no power of 2" },
    { BRIDGE_ENUM, "uint8_t { A = 0x"
        "0000000000000000000000000000000000000000"
        "00000000000000000000000" "1 }", "'0x000" },
    { BRIDGE_BITMASK, "int16_t { A = 1 }", "'int16_t'" },
    { BRIDGE_BITMASK, "int32_t { A = 1 }", "'int32_t'" },
    { BRIDGE_ENUM, "int32_t { A = - 1 }", "'-'" },
    { BRIDGE_STRUCT, "{ float x[-1]; }", "'-1'" },
    { BRIDGE_STRUCT, "{ double x[1000000000]; }", "'1000000000'" },
    { BRIDGE_STRUCT, "{ float ~; }", "'~'" },
    { BRIDGE_STRUCT, "{ float x[2x]; }", "'2x'" },
    { BRIDGE_ENUM, "uint32_t { A = 99999999999999999999 }",
        "'99999999999999999999'" },
    { BRIDGE_ENUM, "uint16_t { A = -1 }", "'-1'" },
    { BRIDGE_ENUM, "uint16_t { A = 65536 }", "'65536'" },
    { BRIDGE_ENUM, "uint32_t { A = 4294967296 }", "'4294967296'" },
    { BRIDGE_STRUCT, "{ float x; float y; } was { x o; y o; }", "two fields" },
    { BRIDGE_STRUCT, "{ float x; } was { x o; x o; }", "two fields" },
    { BRIDGE_STRUCT, "{ float x; float y; } was { x y; }", "has that name" },
    { BRIDGE_STRUCT, "{ float x; } was { z o; }", "'z', which is no" },
    { BRIDGE_STRUCT, "{ float x; } was { 9 o; }", "'9', which is no" },
    { BRIDGE_STRUCT, "{ float x; } was x o;", "'x' where its old" },
    { BRIDGE_STRUCT, "{ float x; } was { x; }", "';' where an old" },
    { BRIDGE_STRUCT, "{ float x; } was { x o }", "'}' where a rename" },
    { BRIDGE_STRUCT, "{ float x; } was { x o;", "the end of it" },
    { BRIDGE_STRUCT, "{ float x; } was { x o; } junk", "'junk'" },
    { BRIDGE_ENUM, "int32_t { A } was { A B; }", "'was'" },
    { BRIDGE_STRUCT, "{ struct x; }", "'x' where a list goes on" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t x; float items[2]; } l; }",
        "'x' where a list goes on" },
    { BRIDGE_STRUCT, "{ struct { float head; float items[2]; } l; }",
        "'float' where a list goes on" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head float items[2]; } l; }",
        "'float' where a list goes on" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; float items; } l; }",
        "';' where a list goes on" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; float items[n]; } l; }",
        "'n' as the room of field 'l'" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; float items[-2]; } l; }",
        "'-2' as the room of field 'l'" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; float items[2; } l; }",
        "';' where a list goes on" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; float items[2]; float "
        "y; } l; }", "'float' where a list goes on" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; struct items[2]; } l; }",
        "'struct' as the type of the items of a list, which is none" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; Nope items[2]; } l; }",
        "'Nope' as the type of the items of a list, which is none" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; bridge_text_t items[2]; "
        "} l; }", "which holds no string, list or reference" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; bridge_ref_keep_t "
        "items[2]; } l; }", "which holds no string, list or reference" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; float things[2]; } l; }",
        "'things' where a list goes on" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; float items[0]; } l; }",
        "'0' as the room of field 'l'" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; float items[16777217]; "
        "} l; }", "'16777217' as the room of field 'l', and a list" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; float items[2] } l; }",
        "'}' where a list goes on" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; Huge items[16777216]; "
        "} l; }", "more bytes than can be counted, at" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; float items[2]; } "
        "l[2]; }", "'[' after a list, which is no array" },
    { BRIDGE_STRUCT, "{ struct { bridge_items_t head; Empty items[2]; } l; }",
        "'Empty', a type of 0 bytes, at field 'l'" },
    { BRIDGE_STRUCT, "{ Empty; }", "'Empty', a type of 0 bytes, at field '?'" }
};

static int check_refusal(const want_refusal_t *w)
{
    char why[160] = "";
    schema_source_t source = { w->kind, w->text, schema_find_named, nullptr,
        why, sizeof(why) };
    schema_t s;

    if (!schema_parse(&source, &s)) {
        schema_free(&s);
        return (schema_say_failed(w->text, "was accepted"));
    }
    printf("%s: its descriptor %s\n", w->text, why);
    if (strstr(why, w->word))
        return (0);
    printf("FAIL: %s: refused without naming '%s': its descriptor %s\n",
        w->text, w->word, why);
    return (1);
}

int schema_run_refusals(void)
{
    constexpr size_t count = sizeof(SCHEMA_REFUSALS)
        / sizeof(*SCHEMA_REFUSALS);
    int failed = 0;
    size_t i = 0;

    while (i < count) {
        failed += check_refusal(&SCHEMA_REFUSALS[i]);
        i++;
    }
    return (failed);
}

static void fill_probe(const char *probe, const char *word, char *text,
    size_t size)
{
    if (!strcmp(probe, "type"))
        snprintf(text, size, "{ %s v; }", word);
    else if (!strcmp(probe, "after"))
        snprintf(text, size, "{ char a[%s]; double b; }", word);
    else if (!strcmp(probe, "late"))
        snprintf(text, size, "{ double b; char a[%s]; }", word);
    else if (!strcmp(probe, "loose"))
        snprintf(text, size, "{ struct { bridge_items_t head; float "
            "items[%s]; float z; } l; }", word);
    else if (!strcmp(probe, "room"))
        snprintf(text, size, "{ struct { bridge_items_t head; float "
            "items[%s]; } vary; }", word);
    else
        snprintf(text, size, "{ float vary[%s]; }", word);
}

bool schema_is_probe(const char *name)
{
    return (!strcmp(name, "length") || !strcmp(name, "type")
        || !strcmp(name, "after") || !strcmp(name, "late")
        || !strcmp(name, "room") || !strcmp(name, "loose"));
}

int schema_run_probe(const char *probe, const char *word)
{
    char text[160];
    char why[200] = "";
    schema_source_t source = { BRIDGE_STRUCT, text, schema_find_named,
        nullptr, why, sizeof(why) };
    schema_t s;

    fill_probe(probe, word, text, sizeof(text));
    if (schema_parse(&source, &s)) {
        printf("%s: its descriptor %s\n", text, why);
        return (0);
    }
    printf("%s: read\n", text);
    schema_free(&s);
    return (0);
}
