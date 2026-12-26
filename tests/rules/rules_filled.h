/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_FILLED_H
    #define TEST_RULES_FILLED_H

    #include "rules_plan.h"

/*
** The filled rule: a component of random fields, and random settings for
** them. A setting is drawn without a look at what its field takes, or to
** fit it. The model of rules_filled_judge.c gives the bytes of the
** component, or the text of the first refusal.
*/
constexpr uint32_t FILLED_FIELDS = 8;
constexpr uint32_t FILLED_ITEMS = 4;
constexpr uint32_t FILLED_NAMES = 5;
constexpr uint32_t FILLED_ROW = 1024;
constexpr uint32_t FILLED_TEXTS = 64;
constexpr uint32_t FILLED_LONG = 24;
constexpr uint32_t FILLED_WORDS = 256;

enum filled_kind : uint32_t {
    FILLED_BOOL,
    FILLED_CHAR,
    FILLED_I8,
    FILLED_U8,
    FILLED_I16,
    FILLED_U16,
    FILLED_I32,
    FILLED_U32,
    FILLED_I64,
    FILLED_U64,
    FILLED_F32,
    FILLED_F64,
    FILLED_TEXT,
    FILLED_ENUM,
    FILLED_MASK,
    FILLED_STRUCT,
    FILLED_KEEP,
    FILLED_CLEAR,
    FILLED_KINDS
};

/* An enum or a bitmask: its integer, and its constants. */
typedef struct {
    enum filled_kind base;
    char names[FILLED_NAMES][8];
    int64_t values[FILLED_NAMES];
    uint32_t count;
} filled_names_t;

/* A field. It is an array if its items are not 0. */
typedef struct {
    char name[8];
    enum filled_kind kind;
    uint32_t items;
    uint32_t at;
} filled_field_t;

typedef struct {
    uint32_t at;
    const char *is;
} filled_text_t;

typedef struct {
    filled_names_t e;
    filled_names_t b;
    filled_field_t f[FILLED_FIELDS + 2];
    uint32_t count;
    uint32_t size;
    uint32_t align;
    bridge_setting_t s[FILLED_FIELDS + 2];
    uint32_t setting_count;
    bridge_setting_list_t lists[FILLED_FIELDS + 2];
    bridge_value_t items[FILLED_FIELDS + 2][FILLED_ITEMS + 1];
    char words[FILLED_WORDS][FILLED_LONG];
    uint32_t word_count;
    bridge_value_t lines[PLAN_LINES];
    bridge_setting_list_t lines_list;
    plan_t plan;
    uint8_t row[FILLED_ROW];
    filled_text_t texts[FILLED_TEXTS];
    uint32_t text_count;
    char why[256];
} filled_t;

typedef struct {
    const char *name;
    uint32_t size;
    uint32_t align;
    int64_t least;
    int64_t most;
} filled_is_t;

extern const filled_is_t FILLED_IS[FILLED_KINDS];

uint32_t filled_size(const filled_t *x, enum filled_kind k, uint32_t *align);
void filled_draw(filled_t *x, rules_rng_t *r);
void filled_draw_settings(filled_t *x, rules_rng_t *r);
void filled_judge(filled_t *x);

bool rules_filled(rules_try_t *t);

#endif
