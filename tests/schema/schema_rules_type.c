/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "schema_rules.h"

static const schema_type_row_t TYPES[] = {
    { "bool", 0, 1, 1, SCHEMA_BOOL }, { "char", 0, 1, 1, SCHEMA_CHAR },
    { "int8_t", 0, 1, 1, SCHEMA_I8 }, { "uint8_t", 0, 1, 1, SCHEMA_U8 },
    { "int16_t", 0, 2, 2, SCHEMA_I16 }, { "uint16_t", 0, 2, 2, SCHEMA_U16 },
    { "int32_t", 0, 4, 4, SCHEMA_I32 }, { "uint32_t", 0, 4, 4, SCHEMA_U32 },
    { "int64_t", 0, 8, 8, SCHEMA_I64 }, { "uint64_t", 0, 8, 8, SCHEMA_U64 },
    { "float", 0, 4, 4, SCHEMA_F32 }, { "double", 0, 8, 8, SCHEMA_F64 },
    { "bridge_ref_keep_t", 0, 8, 8, SCHEMA_REF_KEEP },
    { "bridge_ref_clear_t", 0, 8, 8, SCHEMA_REF_CLEAR },
    { "bridge_ref_cascade_t", 0, 8, 8, SCHEMA_REF_CASCADE },
    { "bridge_text_t", 0, 8, 4, SCHEMA_TEXT },
    { "Vec", BRIDGE_STRUCT, 12, 4, SCHEMA_STRUCT },
    { "Big", BRIDGE_STRUCT, 256, 8, SCHEMA_STRUCT },
    { "Mode", BRIDGE_ENUM, 2, 2, SCHEMA_ENUM },
    { "Bits", BRIDGE_BITMASK, 4, 4, SCHEMA_BITMASK },
    { "Empty", BRIDGE_STRUCT, 0, 1, SCHEMA_STRUCT },
    { "Odd", BRIDGE_STRUCT, 3, 3, SCHEMA_STRUCT },
    { "Wide", BRIDGE_STRUCT, 16, 16, SCHEMA_STRUCT },
    { "Ragged", BRIDGE_STRUCT, 6, 4, SCHEMA_STRUCT },
    { "Unaligned", BRIDGE_STRUCT, 4, 0, SCHEMA_STRUCT },
    { "Nowhere", 0, 0, 0, SCHEMA_STRUCT }
};
constexpr uint32_t COUNT = sizeof(TYPES) / sizeof(*TYPES);
constexpr uint32_t GOOD = COUNT - 6;

/* A good type, and 1 time in 24 one that no field can have. */
const schema_type_row_t *rules_draw_type(schema_draft_t *d)
{
    if (rules_below(&d->g, 24))
        return (&TYPES[rules_below(&d->g, GOOD)]);
    return (&TYPES[GOOD + rules_below(&d->g, COUNT - GOOD)]);
}

/* What the namespace of the type has declared. */
bool rules_find_type([[maybe_unused]] void *ctx, const char *name,
    schema_named_t *named)
{
    for (uint32_t i = 0; i < COUNT; i++)
        if (TYPES[i].kind && !strcmp(TYPES[i].name, name)) {
            *named = (schema_named_t){ TYPES[i].kind, TYPES[i].size,
                TYPES[i].align, nullptr };
            return (true);
        }
    return (false);
}
