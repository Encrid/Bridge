/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_COPIER_H
    #define TEST_COPIER_H

    #include "test_offsets.h"

    #define BODY_FIELDS { int32_t hp; }
    #define WHEEL_FIELDS { bridge_ref_cascade_t body; bridge_ref_keep_t peer; }

BRIDGE_SCHEMA_STRUCT_TYPE(body_t, BODY_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(body_t, BODY_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(wheel_t, WHEEL_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(wheel_t, WHEEL_FIELDS);

    #ifndef BAD
        #define BAD 0
    #endif

enum copier_type : uint32_t {
    BODY, WHEEL, PREFAB, GPU, SPARK, DUST, FLAG, SMOKE, ASH, TYPES
};

enum copier_name : uint32_t {
    T, W1, W2, X, D, S, C, C1, C2, CD, CS, CC, CX, CF, NAMES
};

extern uint32_t copier_slot[TYPES];
extern uint64_t copier_ids[NAMES];
extern uint32_t copier_frame;
extern uint32_t copier_query[2];

uint32_t copier_clone(const uint64_t *from, uint32_t count, uint64_t *out);

void copier_look(void);

#endif
