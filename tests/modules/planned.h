/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_PLANNED_H
    #define TEST_PLANNED_H

    #include "test_module.h"

constexpr uint32_t PLANNED_MOST = 16;
constexpr uint32_t PLANNED_WATCHERS = 4;
constexpr uint32_t PLANNED_NONE = UINT32_MAX;

typedef struct {
    const char *at;
    const char *end;
} planned_line_t;

typedef struct {
    uint32_t types[PLANNED_MOST];
    uint32_t sizes[PLANNED_MOST];
    uint32_t type_count;
    uint32_t systems[PLANNED_MOST];
    uint32_t drops[PLANNED_MOST];
    uint32_t answers[PLANNED_MOST];
    uint32_t system_count;
    uint32_t policy;
    uint32_t watchers[PLANNED_WATCHERS];
    uint32_t attach[PLANNED_WATCHERS];
    uint32_t watcher_count;
} planned_t;

extern planned_t planned;

uint32_t planned_read_number(planned_line_t *l);
uint32_t planned_read_list(planned_line_t *l, uint32_t *out, uint32_t most);
uint32_t planned_read_word(planned_line_t *l, const char **word);
void planned_declare(const test_api_t *api, planned_line_t *l);
void planned_find(const test_api_t *api, planned_line_t *l);
void planned_add_alone(const test_api_t *api, planned_line_t *l);
void planned_add_system(const test_api_t *api, planned_line_t *l);
void planned_observe(const test_api_t *api, planned_line_t *l);

void planned_tell(const test_api_t *api, uint32_t watcher);
void planned_say(const test_api_t *api, const char *text, uint32_t a0,
    uint32_t a1);

#endif
