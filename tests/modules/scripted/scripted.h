/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_SCRIPTED_H
    #define TEST_SCRIPTED_H

    #include "say.h"

constexpr uint32_t SCRIPTED_STEPS = 16;
constexpr uint32_t SCRIPTED_WORDS = 16;
constexpr uint32_t SCRIPTED_BLOBS = 32;
constexpr uint32_t SCRIPTED_BYTES = 128;
constexpr uint32_t SCRIPTED_ALLOCS = 8;
constexpr uint32_t SCRIPTED_HELD = 4;
constexpr uint32_t SCRIPTED_BLOB = 0x7FFF0000u;
constexpr uint32_t SCRIPTED_LAST_ID = 0x7FFE0000u;
constexpr uint32_t SCRIPTED_LAST_HIGH = 0x7FFD0000u;
constexpr uint32_t SCRIPTED_LAST_AT = 0x7FFC0000u;
constexpr uint32_t SCRIPTED_MARK = 0xFFFF0000u;

enum scripted_entry : uint32_t {
    SCRIPTED_DECLARE,
    SCRIPTED_ADD_SYSTEM,
    SCRIPTED_OBSERVE,
    SCRIPTED_ALLOC,
    SCRIPTED_ATTACH,
    SCRIPTED_SPAWN,
    SCRIPTED_CHECK,
    SCRIPTED_RAW_DECLARE,
    SCRIPTED_RAW_ADD_SYSTEM,
    SCRIPTED_RAW_OBSERVE,
    SCRIPTED_DESTROY,
    SCRIPTED_DETACH,
    SCRIPTED_SEND,
    SCRIPTED_QUEUED,
    SCRIPTED_CLONE,
    SCRIPTED_RESIZE,
    SCRIPTED_HOLDERS,
    SCRIPTED_DESCRIBE,
    SCRIPTED_FIND,
    SCRIPTED_ENTRIES
};

typedef struct {
    uint32_t words[SCRIPTED_WORDS];
    uint32_t count;
} scripted_step_t;

typedef struct {
    uint8_t bytes[SCRIPTED_BYTES];
    uint32_t len;
} scripted_blob_t;

typedef struct {
    const test_api_t *api;
    scripted_step_t steps[SCRIPTED_STEPS];
    uint32_t step_count;
    scripted_blob_t blobs[SCRIPTED_BLOBS];
    uint32_t at[SCRIPTED_ALLOCS];
    uint32_t len[SCRIPTED_ALLOCS];
    uint32_t alloc_count;
    uint64_t last_id;
    uint32_t runs;
} scripted_t;

scripted_t *scripted_find(const test_api_t *api, bool make);

void scripted_read(const test_api_t *api, scripted_t *p);

void scripted_do(const test_api_t *api, scripted_t *p, uint32_t when);

uint64_t scripted_take(const test_api_t *api, scripted_t *p, uint32_t w);

uint32_t scripted_state(const test_api_t *api, scripted_t *p,
    const scripted_step_t *s);

void scripted_ask(const test_api_t *api, scripted_t *p,
    const scripted_step_t *s);

void scripted_alloc(const test_api_t *api, scripted_t *p, uint32_t len);

void scripted_check(const test_api_t *api, const scripted_t *p);

#endif
