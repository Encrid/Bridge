/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_SHOWN_H
    #define TEST_SHOWN_H

    #include "bridge_abi.h"
    #include "bridge_schema.h"

    #define POS_FIELDS { int32_t x; int32_t y; }
    #define ONE_FIELDS { int32_t v; }
    #define WORDS_FIELDS { bridge_text_t text; }
    #define LABEL_FIELDS { Words words; }
    #define ZONE_FIELDS { Pos at; int32_t r; }
    #define ZEAL_VALUES { Calm, Keen }

BRIDGE_SCHEMA_STRUCT_TYPE(pos_t, POS_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(pos_t, POS_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(one_t, ONE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(one_t, ONE_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(words_t, WORDS_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(words_t, WORDS_FIELDS);

typedef words_t Words;

BRIDGE_SCHEMA_STRUCT_TYPE(label_t, LABEL_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(label_t, LABEL_FIELDS);

typedef pos_t Pos;

BRIDGE_SCHEMA_STRUCT_TYPE(zone_t, ZONE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(zone_t, ZONE_FIELDS);
BRIDGE_SCHEMA_ENUM_TYPE(zeal_t, int32_t, ZEAL_VALUES);
BRIDGE_SCHEMA_ENUM_DESC(zeal_t, int32_t, ZEAL_VALUES);

void shown_add_systems(const uint32_t *s, uint64_t lone);

#endif
