/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_REFUSER_H
    #define TEST_REFUSER_H

    #include "bridge_schema.h"
    #include "refuser_calls.h"
    #include "test_module.h"

    #ifndef REFUSER_NS
        #define REFUSER_NS t
    #endif
    #define REFUSER_TEXT(ns) #ns
    #define REFUSER_IN(ns, name) REFUSER_TEXT(ns) ":" name
    #define REFUSER_NAME(name) REFUSER_IN(REFUSER_NS, name)
    #ifdef REFUSER_LEAN
        #define ROW_FIELDS { int32_t x; }
    #else
        #define ROW_FIELDS { int32_t x; uint32_t n; }
    #endif
    #ifdef REFUSER_WIDE
        #define WIDE_FIELDS { int32_t x; uint32_t n[1048576]; }
    #else
        #define WIDE_FIELDS ROW_FIELDS
    #endif
    #define ONLY_FIELDS { uint32_t n; }
    #define ONE_FIELDS { uint32_t n; bridge_text_t name; }
    #ifdef REFUSER_APART
        #define ROW_KEPT BRIDGE_SPARSE_SET
    #else
        #define ROW_KEPT BRIDGE_TABLE
    #endif
    #define BAG_FIELDS { BRIDGE_LIST(uint32_t, 2) items; bridge_text_t name; }

BRIDGE_SCHEMA_STRUCT_TYPE(row_t, ROW_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(row_t, ROW_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(wide_t, WIDE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(wide_t, WIDE_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(only_t, ONLY_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(only_t, ONLY_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(one_t, ONE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(one_t, ONE_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(bag_t, BAG_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(bag_t, BAG_FIELDS);

constexpr uint32_t REFUSER_OUTSIDE = 0xFFFFFF00u;

enum refuser_slot : uint32_t {
    REFUSER_ROW,
    REFUSER_NEAR,
    REFUSER_CELL,
    REFUSER_ONE,
    REFUSER_BAG,
    REFUSER_HIT,
    REFUSER_LIT,
    REFUSER_SLOTS
};

/* What an instance keeps, in the bytes that the backend gives to it alone. */
typedef struct {
    uint64_t id;
    uint64_t foreign;
    uint32_t call;
    uint32_t when;
    uint32_t good;
    uint32_t refuse;
    uint32_t runs;
    uint32_t slot[REFUSER_SLOTS];
} refuser_t;
static_assert(sizeof(refuser_t) <= 64);

static inline refuser_t *refuser_get(const test_api_t *api)
{
    return ((refuser_t *)(void *)api->own);
}

int refuser_call(const test_api_t *api, refuser_t *p);

void refuser_add_system(const test_api_t *api, const refuser_t *p,
    const char *name);

#endif
