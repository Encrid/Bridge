/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_HANDOVER_H
    #define TEST_HANDOVER_H

    #include "bridge_schema.h"
    #include "handover_settings.h"
    #include "test_offsets.h"

    #define NUM_FIELDS { uint32_t n; }
    #define WORD_FIELDS { uint32_t n; uint32_t frame; }
    #define PACK_FIELDS { BRIDGE_LIST(uint32_t, 2) items; }
    #define WIDE_FIELDS { BRIDGE_LIST(uint32_t, 2) items; \
        uint32_t more[16384]; }

BRIDGE_SCHEMA_STRUCT_TYPE(num_t, NUM_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(num_t, NUM_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(word_t, WORD_FIELDS);
[[maybe_unused]] BRIDGE_SCHEMA_STRUCT_DESC(word_t, WORD_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(pack_t, PACK_FIELDS);
[[maybe_unused]] BRIDGE_SCHEMA_STRUCT_DESC(pack_t, PACK_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(wide_t, WIDE_FIELDS);
[[maybe_unused]] BRIDGE_SCHEMA_STRUCT_DESC(wide_t, WIDE_FIELDS);

void handover_give(uint64_t id, uint32_t slot, uint32_t count);

/* Says a word of 4 letters of an entity. */
void handover_say(const char *text, uint64_t id, uint32_t value);

/*
** Clones count entities in a row of ids, and says word of each new id. Gives
** where the new ids are in the scratch arena.
*/
uint32_t handover_clone(uint64_t first, uint32_t count, const char *word);

    #define HANDOVER_SEND(slot, n, frame) \
        bridge_send(slot, bridge_put(&(word_t){ n, frame }, \
            sizeof(word_t)))


/* Adds 2 systems that write 1 component in 1 phase, with no order. */
void handover_clash(uint32_t slot);

/* The observer clones count entities, once: see heard. */
void handover_wait(uint32_t slot, uint32_t count);

#endif
