/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_MARKS_H
    #define TEST_MARKS_H

    #include "bridge_schema.h"
    #include "test_offsets.h"

    #define MARKS_FIELDS { int32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(marks_t, MARKS_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(marks_t, MARKS_FIELDS);

    #if defined(MARKS_B_AND)
constexpr uint8_t MARKS_B_OPER = BRIDGE_AND;
    #else
constexpr uint8_t MARKS_B_OPER = BRIDGE_NOT;
    #endif

    #if defined(MARKS_OBS_READ)
constexpr uint8_t MARKS_OBS_ACCESS = BRIDGE_READ;
    #else
constexpr uint8_t MARKS_OBS_ACCESS = BRIDGE_WRITE;
    #endif

    #if defined(MARKS_T_READ)
constexpr uint8_t MARKS_T_ACCESS = BRIDGE_READ;
    #else
constexpr uint8_t MARKS_T_ACCESS = BRIDGE_WRITE;
    #endif

    #if defined(MARKS_STRAY_WRITE)
constexpr uint8_t MARKS_STRAY_ACCESS = BRIDGE_WRITE;
    #else
constexpr uint8_t MARKS_STRAY_ACCESS = BRIDGE_READ;
    #endif

enum marks_type : uint32_t {
    MARKS_A,
    MARKS_B,
    MARKS_T,
    MARKS_G,
    MARKS_TYPES
};

extern uint32_t marks_slot[MARKS_TYPES];

void marks_say_spans(const char *what, uint32_t len, uint32_t query);
void marks_add_see(void);
void marks_add_write(void);
void marks_add_idle(void);
void marks_add_rows(void);
void marks_add_raw(void);
void marks_add_level(void);
void marks_flip(uint32_t q);
void marks_walk(uint32_t q);
void marks_add_kept(void);
void marks_add_order(void);
void marks_add_now(void);

#endif
