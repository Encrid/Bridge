/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_TERMS_H
    #define TEST_TERMS_H

    #include "test_offsets.h"

    #define COUNT_FIELDS { int32_t n; }
    #define OWNED_FIELDS { bridge_ref_clear_t owner; }

BRIDGE_SCHEMA_STRUCT_TYPE(count_t, COUNT_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(count_t, COUNT_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(owned_t, OWNED_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(owned_t, OWNED_FIELDS);

enum terms_type : uint32_t {
    SA, SB, ITEM, PLAYER, OTHER, TYPES
};

extern uint32_t terms_slot[TYPES];
extern uint32_t terms_query[3];
extern uint32_t terms_frame;

BRIDGE_EXPORT(init) int init(void);

#endif
