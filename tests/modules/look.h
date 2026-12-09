/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_LOOK_H
    #define TEST_LOOK_H

    #include "test_module.h"

    #ifndef LOOK_BAD
        #define LOOK_BAD 0
    #endif
    #ifndef LOOK_AT_ZERO
        #define LOOK_AT_ZERO 0
    #endif
    #ifndef LOOK_NAME_LEN
        #define LOOK_NAME_LEN 0
    #endif
    #ifndef LOOK_NAME_AT_ZERO
        #define LOOK_NAME_AT_ZERO 0
    #endif
    #ifndef LOOK_OUT_AT_ZERO
        #define LOOK_OUT_AT_ZERO 0
    #endif
    #ifndef LOOK_OUT_SHIFT
        #define LOOK_OUT_SHIFT 0
    #endif
    #ifndef LOOK_SHORT
        #define LOOK_SHORT 1
    #endif
    #ifndef LOOK_ZERO
        #define LOOK_ZERO 12
    #endif

typedef struct {
    const char *name;
    uint32_t name_len;
    uint32_t index;
    uint32_t out;
    uint32_t room;
} look_t;

uint32_t look_room(const test_api_t *api, uint32_t len);

uint32_t look_up(const test_api_t *api, const look_t *q);

uint32_t look_find(const test_api_t *api, look_t *q);

void look_say(const test_api_t *api, const char *text);

void look_tell(const test_api_t *api, uint32_t out);

void look_walk(const test_api_t *api);

void look_edges(const test_api_t *api);

void look_name(const test_api_t *api, const char *name, uint32_t len);

void look_bad(const test_api_t *api);

#endif
