/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_NOTE_H
    #define TEST_NOTE_H

    #include <stdint.h>

    #include "bridge_schema.h"

    #define NOTE_FIELDS { \
        uint32_t seen; \
    }

BRIDGE_SCHEMA_STRUCT_TYPE(note_t, NOTE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(note_t, NOTE_FIELDS);

#endif
