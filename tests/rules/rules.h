/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_H
    #define TEST_RULES_H

    #include <string.h>

    #include "host.h"
    #include "rules_inputs.h"

constexpr uint32_t RULES_SMALL = 50;
constexpr uint32_t RULES_LARGE = 50000;
constexpr uint32_t RULES_SIZES = 4;
constexpr uint32_t RULES_PAGES = 512;
constexpr uint32_t RULES_GAPS = 16;
constexpr uint32_t RULES_ROOM = RULES_LARGE + 512;
constexpr uint32_t RULES_TYPES = 8;
constexpr uint32_t RULES_STEPS = 12;
constexpr uint32_t RULES_TRIALS = 48;
constexpr uint32_t RULES_SECTIONS = 11;

enum rules_type : uint32_t {
    RULES_POS,
    RULES_MARK,
    RULES_LIT,
    RULES_NEAR,
    RULES_CELL,
    RULES_WORLD,
    RULES_LABEL,
    RULES_ZONE
};

typedef struct {
    uint64_t state;
} rules_rng_t;

typedef struct {
    host_t h;
    uint64_t ids[RULES_ROOM];
    uint32_t count;
    uint32_t base;
    uint32_t types[RULES_TYPES];
    uint32_t since;
    uint32_t changes;
    uint32_t refused;
    uint32_t lists_refused;
    uint32_t odd;
    uint32_t old_list;
    uint32_t foreign;
    uint32_t lists;
    uint32_t list_cut;
} rules_world_t;

typedef struct {
    uint8_t *at;
    int64_t len;
} rules_bytes_t;

typedef struct {
    uint64_t seed;
    uint64_t first;
    const char *flag;
    uint32_t sizes;
    uint64_t changes;
    uint64_t lists_refused;
    uint64_t lists;
    uint64_t odd;
    uint64_t skipped;
    uint64_t foreign;
    uint64_t refused;
    uint64_t merged;
    char why[512];
} rules_try_t;

typedef struct {
    uint32_t whole;
    uint32_t count;
    uint64_t rest;
    uint32_t pages[RULES_PAGES];
} rules_index_t;

typedef struct {
    uint32_t gaps;
    uint32_t entries;
    uint64_t rest;
} rules_space_t;

typedef bool (*rules_rule_fn_t)(rules_try_t *t);

typedef struct {
    const char *name;
    rules_rule_fn_t run;
} rules_entry_t;

void rules_need(const char *what, uint64_t count);

/*
** A number of a seed for a choice of 2 or 4. The seeds whose worlds go back have
** 2 as their last 2 bits, so those bits alone would give them 1 choice.
*/
uint32_t rules_turn(uint64_t seed);

typedef uint32_t (*rules_area_fn_t)(const rules_entry_t **rules);

uint32_t rules_area_image(const rules_entry_t **rules);
uint32_t rules_area_reload(const rules_entry_t **rules);
uint32_t rules_area_load(const rules_entry_t **rules);
uint32_t rules_area_schedule(const rules_entry_t **rules);
uint32_t rules_area_read(const rules_entry_t **rules);
uint32_t rules_area_abi(const rules_entry_t **rules);
uint32_t rules_area_world(const rules_entry_t **rules);

uint64_t rules_next(rules_rng_t *r);
uint32_t rules_below(rules_rng_t *r, uint32_t n);

const char *rules_last_say(void);
void rules_forget(void);
void rules_hear(void *ud, const bridge_record_t *r);

int rules_open(rules_world_t *s, uint64_t seed, uint32_t count);
int rules_open_with(rules_world_t *s, uint64_t seed, uint32_t count,
    void (*set)(host_t *h));
int rules_load_shown(rules_world_t *s);
void rules_find_types(rules_world_t *s);
void rules_close(rules_world_t *s, rules_try_t *t);
bool rules_took_all(rules_try_t *t, bool ok, bool lists);
void rules_frame(rules_world_t *s);
static inline uint32_t rules_u32(const uint8_t *at)
{
    uint32_t v;

    memcpy(&v, at, sizeof(v));
    return (v);
}

bool rules_join(rules_world_t *s, rules_bytes_t image, rules_try_t *t);
void rules_advance(rules_world_t *s, rules_rng_t *r, int frames);
void rules_spawn(rules_world_t *s, rules_rng_t *r);
void rules_step(rules_world_t *s, rules_rng_t *r, bool each);

bool kept_fail(rules_try_t *t, const char *format, ...);
bool rules_reached(const rules_try_t *t, const char *part,
    const char *const *names, const uint32_t *reached, uint32_t n);
rules_bytes_t rules_take(bridge_world_t *w, int64_t since);
bool rules_takes_own(bridge_world_t *w);
bool rules_same(rules_bytes_t a, rules_bytes_t b, rules_try_t *t,
    const char *what);
bool rules_has(bridge_world_t *w, rules_bytes_t image, uint8_t *room,
    rules_try_t *t, const char *what);
uint64_t rules_section(rules_bytes_t b, uint32_t id, uint64_t *at);
uint32_t rules_find_section(rules_bytes_t b, uint64_t *at);
uint32_t rules_count_sections(rules_bytes_t b);

/*
** The rest of a section. Past its end a read gives null, or 2 words of
** UINT32_MAX, and the reader stays past: then no answer of it counts.
*/
typedef struct {
    uint8_t *at;
    uint64_t left;
    bool past;
} rules_read_t;

rules_read_t rules_open_section(rules_bytes_t b, uint32_t id);
void *rules_read(rules_read_t *r, uint64_t n);
bool rules_read_words(rules_read_t *r, uint32_t v[2]);

/* Both images have the section, with the same bytes. */
bool rules_same_section(rules_bytes_t a, rules_bytes_t b, uint32_t id);
uint64_t rules_hash(rules_bytes_t b);
bool rules_read_index(rules_bytes_t d, rules_index_t *x);
bool rules_read_space(rules_bytes_t d, rules_space_t *x);
bool rules_page_changed(rules_bytes_t was, rules_bytes_t now, uint32_t page);

/* A claim of each world that goes on by a delta: rules_inputs_delta.c. */
void inputs_judge_delta(rules_bytes_t before, rules_bytes_t after,
    rules_bytes_t delta);

rules_bytes_t rules_guard(const uint8_t *at, int64_t len);
void rules_unguard(rules_bytes_t b);

bool rules_delta(rules_try_t *t);
bool rules_size(rules_try_t *t);
bool rules_determinism(rules_try_t *t);

#endif
