/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_FOLLOW_H
    #define TEST_FOLLOW_H

    #include "test_offsets.h"

    #define ITEM_FIELDS { bridge_ref_clear_t owner; }
    #define LOOT_FIELDS { bridge_ref_cascade_t box; bridge_ref_clear_t owner; }
    #define KEEP_FIELDS { bridge_ref_keep_t who; }
    #define MARK_FIELDS { int32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(item_t, ITEM_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(item_t, ITEM_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(loot_t, LOOT_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(loot_t, LOOT_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(keep_t, KEEP_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(keep_t, KEEP_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(mark_t, MARK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(mark_t, MARK_FIELDS);

enum follow_type : uint32_t {
    ITEM, LOOT, KEEP, PLAYER, MARK, RICH, BADGE, ABSENT, SOLO, TYPES
};

enum follow_name : uint32_t {
    P1, P2, P3, N1, N2, I1, I2, I3, I4, I5, I6, B1, B2, L1, BOX, NAMES
};

enum follow_query : uint32_t {
    HAS, LACKS, RICHES, SKIP, BADGES, PICK, POOR, LOOTS, SOLOS, BOTH,
    QUERIES
};

extern uint32_t follow_slot[TYPES];
extern uint32_t follow_query[QUERIES];
extern uint64_t follow_ids[NAMES];
extern uint32_t follow_frame;

void follow_say(enum follow_query q);

int follow_bad(int bad);

#endif
