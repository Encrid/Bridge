/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_AREA_WORLD_H
    #define TEST_RULES_AREA_WORLD_H

    #include "rules.h"

constexpr uint32_t WORLD_KEYS = 12;
constexpr uint32_t WORLD_LINES = 64;
constexpr uint32_t WORLD_TEXT = 48;
constexpr char WORLD_ME[] = "game:settings@0.1.0";
constexpr char WORLD_FIRST[] = "game:first@0.1.0";

enum world_key : uint32_t {
    WORLD_VSYNC,
    WORLD_WIDTH,
    WORLD_SCALE,
    WORLD_MODE,
    WORLD_TITLE,
    WORLD_PATH,
    WORLD_SMALL,
    WORLD_FLAGS,
    WORLD_RATIO,
    WORLD_BIG,
    WORLD_LETTER,
    WORLD_LONE
};

enum world_kind : uint32_t {
    WORLD_NONE,
    WORLD_VALID,
    WORLD_TAKEN,
    WORLD_UNSET,
    WORLD_UNDECLARED,
    WORLD_TABLE,
    WORLD_NO_FIELD,
    WORLD_MISFIT,
    WORLD_RANGE,
    WORLD_BEYOND,
    WORLD_NAME,
    WORLD_LONG,
    WORLD_HEAP,
    WORLD_KINDS
};

typedef struct {
    bool vsync;
    int32_t width;
    float scale;
    int8_t mode;
    char title[16];
    bridge_text_t path;
    uint8_t small;
    uint32_t flags;
    double ratio;
    int64_t big;
    char letter[1];
    int32_t lone[1];
} world_settings_t;

typedef struct {
    const char *name;
    uint32_t takes;
    uint32_t size;
    uint32_t at;
    const char *is;
} world_key_t;

typedef struct {
    bridge_setting_t s[WORLD_KEYS + 1];
    uint32_t count;
    uint32_t kind;
    bool set[WORLD_KEYS];
    uint8_t want[WORLD_KEYS][8];
    char text[3][WORLD_TEXT];
    bridge_value_t item;
    bridge_setting_list_t list;
    const char *config;
    const char *file;
    const char *identity;
    char why[256];
} world_table_t;

typedef struct {
    host_t h;
    rules_rng_t r;
    rules_try_t *t;
    uint32_t reached[WORLD_KINDS];
    int focus;
    bool swap;
} world_run_t;

typedef struct {
    char identity[64];
    char system[32];
    char text[80];
    uint32_t len;
    uint32_t barriers;
    uint32_t arg[2];
    uint8_t level;
} world_line_t;

constexpr uint32_t WORLD_EACH = 7;

typedef struct {
    const char *text[WORLD_EACH];
    uint32_t arg[WORLD_EACH][2];
} world_want_t;

typedef bool (*world_kind_fn_t)(world_run_t *a);

extern const world_key_t WORLD_KEY[WORLD_KEYS];
extern const char *const WORLD_KIND[WORLD_KINDS];
extern const char *const WORLD_MODES[3];

void world_hear(void *ud, const bridge_record_t *r);
void world_forget(void);
const char *world_heard(void);
uint32_t world_count_lines(void);
const world_line_t *world_get_line(uint32_t i);

bool world_fail(rules_try_t *t, const char *format, ...);
void world_set_host(host_t *h);

void world_start(world_table_t *t, const char *identity);
void world_make(world_run_t *a, world_table_t *t, uint32_t skip);
void world_fill(world_table_t *t, rules_rng_t *r, uint32_t skip, int alt);
void world_insert(world_table_t *t, rules_rng_t *r, bridge_setting_t s);
void world_put_text(char *at, rules_rng_t *r, uint32_t least, uint32_t most);

void world_put_value(world_table_t *t, uint32_t k, rules_rng_t *r, int alt);
bool world_try(world_run_t *a, world_table_t *t, uint32_t kind);
bool world_alone(world_run_t *a, world_table_t *t, uint32_t kind,
    int64_t heap);

bool world_kind_none(world_run_t *a);
bool world_kind_valid(world_run_t *a);
bool world_kind_taken(world_run_t *a);
bool world_kind_unset(world_run_t *a);
bool world_kind_undeclared(world_run_t *a);
bool world_kind_table(world_run_t *a);
bool world_kind_no_field(world_run_t *a);
bool world_kind_misfit(world_run_t *a);
bool world_kind_range(world_run_t *a);
bool world_kind_beyond(world_run_t *a);
bool world_kind_name(world_run_t *a);
bool world_kind_long(world_run_t *a);
bool world_kind_heap(world_run_t *a);

void world_make_log(world_table_t *t, rules_rng_t *r);
void world_want_log(const world_table_t *t, world_want_t *w);

bool rules_settings(rules_try_t *t);
bool rules_log(rules_try_t *t);
bool rules_create(rules_try_t *t);
bool rules_slices(rules_try_t *t);

#endif
