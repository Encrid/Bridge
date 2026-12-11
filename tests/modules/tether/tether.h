/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_TETHER_H
    #define TEST_TETHER_H

    #include "test_offsets.h"

    #define LINK_FIELDS \
        { bridge_ref_clear_t owner; bridge_ref_cascade_t parent; }
    #define MANY_FIELDS { link_t links[2]; bridge_ref_keep_t free; }
    #define MARK_FIELDS { uint32_t v; }
    #define BOSS_FIELDS { bridge_ref_clear_t who; }

BRIDGE_SCHEMA_STRUCT_TYPE(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(many_t, MANY_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(many_t, MANY_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(mark_t, MARK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(mark_t, MARK_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(boss_t, BOSS_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(boss_t, BOSS_FIELDS);

enum tether_name : uint32_t {
    A, B, H1, H2, H3, H4, H5, C0, C1, C2, D, T, H6, H7, H8, H9, E0, E1,
    NONE
};

constexpr uint64_t TETHER_GONE = UINT64_MAX;

extern uint32_t tether_link;
extern uint32_t tether_many;
extern uint32_t tether_mark;
extern uint32_t tether_boss;
extern uint32_t tether_spot;
extern uint64_t tether_ids[NONE];
extern uint32_t tether_frame;

void tether_look(uint32_t frame);

uint64_t tether_get(enum tether_name at, uint32_t slot, uint32_t field);

#endif
