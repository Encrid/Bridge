/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_AIMER_H
    #define TEST_AIMER_H

    #include "bridge_schema.h"
    #include "test_offsets.h"

    #define LINK_FIELDS { bridge_ref_clear_t to; }
    #define LIT_FIELDS { uint32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(lit_t, LIT_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(lit_t, LIT_FIELDS);

enum aimer_type : uint32_t { LINK, LIT, NEAR, PAD, TYPES };

extern uint32_t aimer_slot[TYPES];
extern uint32_t aimer_queries[3];
extern uint32_t aimer_ended;

void aimer_flip(uint64_t id);
bool aimer_press(uint64_t id);
void aimer_add_end(void);

#endif
