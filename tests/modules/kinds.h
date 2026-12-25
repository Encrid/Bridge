/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_KINDS_H
    #define TEST_KINDS_H

    #include "bridge_abi.h"
    #include "vec2.h"

    #ifdef TURNED
        #define TEAM_VALUES { \
            RED, \
            GREEN, \
            BLUE = 9 \
        }
        #define FLAGS_VALUES { \
            SOLID = 1, \
            HIDDEN = 0x4000 \
        }
    #else
        #define TEAM_VALUES { \
            RED, \
            GREEN, \
            BLUE = 7 \
        }
        #define FLAGS_VALUES { \
            SOLID = 1, \
            HIDDEN = 0x8000 \
        }
    #endif
    #if defined(TURNED)
        #define BODY_FIELDS { \
            double mass; \
            bool alive; \
            bridge_text_t label; \
            uint8_t one[1]; \
            int64_t big; \
            flags_t flags; \
            team_t team; \
            vec2_t path[3]; \
            vec2_t at; \
        }
    #elif defined(WIDE)
        #define BODY_FIELDS { \
            vec2_t at; \
            vec2_t path[3]; \
            team_t team; \
            flags_t flags; \
            int64_t big; \
            uint8_t one[1]; \
            bridge_text_t label; \
            bool alive; \
            double mass; \
            float extra; \
        }
    #else
        #define BODY_FIELDS { \
            vec2_t at; \
            vec2_t path[3]; \
            team_t team; \
            flags_t flags; \
            int64_t big; \
            uint8_t one[1]; \
            bridge_text_t label; \
            bool alive; \
            double mass; \
        }
    #endif

BRIDGE_SCHEMA_ENUM_TYPE(team_t, uint8_t, TEAM_VALUES);
BRIDGE_SCHEMA_ENUM_DESC(team_t, uint8_t, TEAM_VALUES);
BRIDGE_SCHEMA_BITMASK_TYPE(flags_t, uint16_t, FLAGS_VALUES);
BRIDGE_SCHEMA_BITMASK_DESC(flags_t, uint16_t, FLAGS_VALUES);
BRIDGE_SCHEMA_STRUCT_TYPE(body_t, BODY_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(body_t, BODY_FIELDS);

#endif
