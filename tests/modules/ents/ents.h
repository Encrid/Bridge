/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_ENTS_H
    #define TEST_ENTS_H

    #include "test_offsets.h"

    #define HP_FIELDS { int32_t hp; }
    #define LINK_FIELDS { bridge_ref_clear_t owner; }
    #define PEER_FIELDS { bridge_ref_keep_t peer; }
    #if defined(ENTS_PLAIN)
        #define REFS_FIELDS { uint64_t keep; uint64_t clear; \
            uint64_t cascade; }
    #else
        #define REFS_FIELDS { bridge_ref_keep_t keep; \
            bridge_ref_clear_t clear; bridge_ref_cascade_t cascade; }
    #endif

BRIDGE_SCHEMA_STRUCT_TYPE(hp_t, HP_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(hp_t, HP_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(peer_t, PEER_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(peer_t, PEER_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(refs_t, REFS_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(refs_t, REFS_FIELDS);

enum ents_type : uint32_t {
    BODY, LINK, PEER, GPU, ONE, REFS, TYPES
};

enum ents_name : uint32_t {
    A, H, T, K, X, C0, C1, C2, CK, NAMES
};

extern uint32_t ents_slot[TYPES];
extern uint32_t ents_query[3];
extern uint64_t ents_ids[NAMES];
extern uint32_t ents_frame;

#endif
