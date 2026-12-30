/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_PLANNED_H
    #define TEST_PLANNED_H

    #include "played.h"
    #include "test_module.h"

constexpr uint32_t PLANNED_MOST = 16;
constexpr uint32_t PLANNED_WATCHERS = 4;
constexpr uint32_t PLANNED_NONE = UINT32_MAX;
constexpr uint32_t PLANNED_CALLS = 400;
constexpr uint32_t PLANNED_ACTORS = 8;
constexpr uint32_t PLANNED_TURNS = 12;
constexpr uint32_t PLANNED_LINES = 32;

/*
** Who makes the calls of a plan: the actors ca and cb, then the observers oa
** to od, then init or reload, and shutdown.
*/
enum planned_actor : uint32_t {
    PLANNED_WATCHES = 2,
    PLANNED_STARTS = 6,
    PLANNED_ENDS = 7
};

typedef struct {
    const char *at;
    const char *end;
} planned_line_t;

/* A call that the system of an actor makes at a run of it, from 1. */
typedef struct {
    uint32_t actor;
    uint32_t run;
    uint32_t w[PLAYED_WORDS];
} planned_call_t;

/* What the runs of a system or an observer answer, in turn. */
typedef struct {
    uint32_t answers[PLANNED_TURNS];
    uint32_t count;
    uint32_t run;
} planned_turns_t;

/* The barriers of the header that the module saw. They never go back. */
typedef struct {
    uint32_t queued;
    uint32_t drained;
    uint32_t told[PLANNED_WATCHERS];
} planned_noted_t;

typedef struct {
    uint32_t types[PLANNED_MOST];
    uint32_t sizes[PLANNED_MOST];
    uint32_t aligns[PLANNED_MOST];
    uint32_t counted[3];
    uint32_t layouts[PLANNED_MOST];
    const uint8_t *home;
    uint32_t turn;
    bool ended;
    uint32_t kinds[PLANNED_MOST];
    bool refs[PLANNED_MOST];
    bool nested[PLANNED_MOST];
    bool sparse[PLANNED_MOST];
    bool plain[PLANNED_MOST];
    bool sliced[PLANNED_MOST];
    bool alone[PLANNED_MOST];
    uint32_t type_count;
    uint32_t systems[PLANNED_MOST];
    uint32_t drops[PLANNED_MOST];
    uint32_t adds[PLANNED_MOST];
    bool copies[PLANNED_MOST];
    uint32_t answers[PLANNED_MOST];
    uint32_t system_count;
    uint32_t policy;
    uint32_t leads;
    uint32_t skips;
    uint32_t grows[3];
    uint32_t grown[2];
    uint32_t sought;
    uint32_t stem_len;
    char stem[24];
    uint32_t kept_at;
    uint32_t gives;
    uint32_t share[2];
    uint32_t share_len;
    bool follows;
    bool lists[PLANNED_MOST];
    bridge_term_t stated[8];
    bridge_term_t asked[PLANNED_MOST + PLANNED_WATCHERS][8];
    uint32_t asked_count[PLANNED_MOST + PLANNED_WATCHERS];
    uint32_t watchers[PLANNED_WATCHERS];
    uint32_t attach[PLANNED_WATCHERS];
    uint32_t hears[PLANNED_WATCHERS];
    bool valued[PLANNED_WATCHERS];
    uint32_t watcher_count;
    uint32_t term_size;
    uint32_t repeats;
    planned_call_t calls[PLANNED_CALLS];
    uint32_t call_count;
    uint32_t raw_count;
    uint32_t actor_count;
    uint32_t actors[PLANNED_WATCHES];
    uint32_t runs[PLANNED_ACTORS];
    uint64_t made[PLAYED_MADE];
    uint32_t made_count;
    planned_turns_t turns[2][PLANNED_ACTORS];
    uint32_t token;
    uint32_t first;
    uint32_t last;
    uint64_t doomed;
    uint64_t target;
    uint32_t room;
    planned_noted_t noted;
    uint32_t lines_raw[PLANNED_LINES][5];
    uint32_t line_count;
    uint32_t line_run;
    uint32_t late_when;
    uint32_t late_entry;
    uint32_t late_words;
    uint32_t units;
    uint32_t rest;
} planned_t;

extern planned_t planned;

uint32_t planned_read_number(planned_line_t *l);
uint32_t planned_read_list(planned_line_t *l, uint32_t *out, uint32_t most);
uint32_t planned_read_word(planned_line_t *l, const char **word);
void planned_declare(const test_api_t *api, planned_line_t *l);
void planned_call_raw(const test_api_t *api, planned_line_t *l);
void planned_repeat_raw(const test_api_t *api);
void planned_set_ends(const test_api_t *api, planned_line_t *l);
void planned_tell_end(const test_api_t *api);
int planned_end(const test_api_t *api, uint32_t how);
void planned_declare_raw(const test_api_t *api, planned_line_t *l);
void planned_find(const test_api_t *api, planned_line_t *l);
void planned_set_seek(const test_api_t *api, planned_line_t *l);
void planned_seek(const test_api_t *api);
void planned_say_head(const test_api_t *api, bool words);
void planned_say_owned(const test_api_t *api);
void planned_say_worth(const test_api_t *api);
void planned_add_lines(const test_api_t *api, planned_line_t *l);
void planned_put_lines(const test_api_t *api);
void planned_set_late(const test_api_t *api, planned_line_t *l);
void planned_call_late(const test_api_t *api, uint32_t when);
void planned_use(const test_api_t *api, planned_line_t *l);
void planned_work(const test_api_t *api, bool sliced);
void planned_rest(const test_api_t *api);
void planned_add_alone(const test_api_t *api, planned_line_t *l);
void planned_add_filter(const test_api_t *api, planned_line_t *l);
void planned_add_system(const test_api_t *api, planned_line_t *l);
void planned_observe(const test_api_t *api, planned_line_t *l);
void planned_add_actor(const test_api_t *api, planned_line_t *l);
void planned_add_calls(const test_api_t *api, planned_line_t *l);
void planned_add_answers(const test_api_t *api, planned_line_t *l);
int planned_answer(const test_api_t *api, uint32_t kind, uint32_t k);
void planned_add_kind(const test_api_t *api, planned_line_t *l);
void planned_state_lists(const test_api_t *api, planned_line_t *l);
void planned_state_raw(const test_api_t *api, planned_line_t *l);
void planned_add_ids(const test_api_t *api, planned_line_t *l);
int planned_act(const test_api_t *api, uint32_t actor);
void planned_play(const test_api_t *api, const uint32_t *w);
void planned_hear(const test_api_t *api, uint32_t watcher);
uint32_t planned_put_value(const test_api_t *api, uint32_t type,
    uint32_t seed);

void planned_tell(const test_api_t *api, uint32_t watcher);
void planned_write_share(const test_api_t *api);
void planned_queue(const test_api_t *api);
bool planned_see(const test_api_t *api, uint32_t k);
bool planned_see_whole(const test_api_t *api);
bool planned_see_rows(const test_api_t *api);
bool planned_see_lists(const test_api_t *api);
void planned_grow(const test_api_t *api, uint32_t k);
void planned_keep_plan(const test_api_t *api);
bool planned_swap_plan(const uint8_t *home);
void planned_drop_plan(const uint8_t *home);
void planned_note_ids(const test_api_t *api);
bool planned_see_kept(const test_api_t *api, uint32_t k);
bool planned_see_ways(const test_api_t *api, uint32_t k);
bool planned_see_access(const test_api_t *api, uint32_t k);
bool planned_see_table(const test_api_t *api);
bool planned_see_room(const test_api_t *api);
void planned_flip_item(const test_api_t *api, uint8_t *list);
bool planned_see_share(const test_api_t *api, uint32_t at, uint32_t len);
bool planned_see_scratch(const test_api_t *api, uint32_t k);
uint32_t planned_count_carriers(const test_api_t *api);
void planned_say_living(const test_api_t *api);
void planned_say_seen(const test_api_t *api, uint32_t k);
void planned_say(const test_api_t *api, const char *text, uint32_t a0,
    uint32_t a1);

#endif
