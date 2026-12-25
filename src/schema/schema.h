/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_SCHEMA_H
    #define BRIDGE_SRC_SCHEMA_H

    #include <stddef.h>

    #include "bridge_abi.h"

enum schema_kind : uint8_t {
    SCHEMA_BOOL = BRIDGE_FIELD_BOOL,
    SCHEMA_CHAR = BRIDGE_FIELD_CHAR,
    SCHEMA_I8 = BRIDGE_FIELD_INT8,
    SCHEMA_U8 = BRIDGE_FIELD_UINT8,
    SCHEMA_I16 = BRIDGE_FIELD_INT16,
    SCHEMA_U16 = BRIDGE_FIELD_UINT16,
    SCHEMA_I32 = BRIDGE_FIELD_INT32,
    SCHEMA_U32 = BRIDGE_FIELD_UINT32,
    SCHEMA_I64 = BRIDGE_FIELD_INT64,
    SCHEMA_U64 = BRIDGE_FIELD_UINT64,
    SCHEMA_F32 = BRIDGE_FIELD_FLOAT,
    SCHEMA_F64 = BRIDGE_FIELD_DOUBLE,
    SCHEMA_ENUM = BRIDGE_FIELD_ENUM,
    SCHEMA_BITMASK = BRIDGE_FIELD_BITMASK,
    SCHEMA_TEXT = BRIDGE_FIELD_TEXT,
    SCHEMA_STRUCT = BRIDGE_FIELD_STRUCT,
    SCHEMA_REF_KEEP = BRIDGE_FIELD_REF_KEEP,
    SCHEMA_REF_CLEAR = BRIDGE_FIELD_REF_CLEAR,
    SCHEMA_REF_CASCADE = BRIDGE_FIELD_REF_CASCADE,
    SCHEMA_LIST = BRIDGE_FIELD_LIST
};

typedef struct {
    const char *name;
    uint32_t offset;
    uint32_t count;
    enum schema_kind kind;
    void *type;
    bool array;
    uint32_t size;
    char *was;
    enum schema_kind item;
    uint32_t room;
    uint32_t item_size;
} schema_field_t;

typedef struct {
    enum bridge_kind kind;
    uint32_t size;
    uint32_t align;
    void *type;
} schema_named_t;

typedef bool (*schema_find_t)(void *ctx, const char *name,
    schema_named_t *named);

typedef struct {
    char *name;
    int64_t value;
} schema_constant_t;

typedef struct {
    const char *name;
    uint32_t at;
} schema_name_t;

typedef struct {
    uint32_t size;
    uint32_t align;
    enum schema_kind base;
    schema_field_t *fields;
    uint32_t field_count;
    schema_constant_t *constants;
    uint32_t constant_count;
} schema_t;

typedef struct {
    enum bridge_kind kind;
    const char *text;
    schema_find_t find;
    void *ctx;
    char *why;
    size_t why_len;
    bool old;
} schema_source_t;

[[nodiscard]] int schema_parse(const schema_source_t *source, schema_t *out);

const char *schema_given_name(enum schema_kind kind);

void schema_free(schema_t *s);

bool schema_was(const schema_field_t *field, const char *name);

void schema_sort_names(schema_name_t *names, uint32_t count);

[[nodiscard]] uint32_t schema_find_name(const schema_name_t *names,
    uint32_t count, const char *name);

schema_field_t *schema_field_named(const schema_t *s, const char *name);

#endif
