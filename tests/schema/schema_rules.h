/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_TESTS_SCHEMA_RULES_H
    #define BRIDGE_TESTS_SCHEMA_RULES_H

    #include "schema.h"

/*
** The rule of the descriptors: a seed draws a struct, an enum or a bitmask,
** and writes it as words. The model lays it out as it draws it, by
** docs/extern/bridge_schema.h.md, and keeps the first refusal if a number,
** a name or a type of it is past a limit. Then the text of the words, with
** any white space, gives that layout, or that refusal. A text that ends
** early, or that has a wrong word, is refused at that word.
*/
constexpr uint32_t RULES_WORDS = 256;
constexpr uint32_t RULES_WORD = 96;
constexpr uint32_t RULES_FIELDS = 7;
constexpr uint32_t RULES_TEXT = 1 << 15;
constexpr uint64_t RULES_STRUCT = 4294967287;
constexpr uint64_t RULES_LIST = 2147483647;
constexpr uint64_t RULES_ROOM = 16777216;

/* What is wrong on purpose, for a false row. */
typedef enum {
    WRONG_NOTHING, WRONG_PACKED, WRONG_LIMIT, WRONG_WORD, WRONG_REFUSED,
    WRONGS
} schema_wrong_t;

typedef struct {
    uint64_t state;
} schema_rng_t;

typedef struct {
    char name[RULES_WORD];
    uint32_t offset;
    uint32_t count;
    enum schema_kind kind;
    bool array;
    uint32_t size;
    uint32_t room;
    enum schema_kind item;
    uint32_t item_size;
    char was[2][RULES_WORD];
    uint32_t was_count;
} schema_want_t;

typedef struct {
    schema_rng_t g;
    schema_wrong_t wrong;
    enum bridge_kind kind;
    char word[RULES_WORDS][RULES_WORD];
    uint32_t count;
    uint32_t was_at;
    schema_want_t f[RULES_FIELDS];
    int64_t value[RULES_FIELDS];
    uint32_t fields;
    uint32_t olds;
    enum schema_kind base;
    uint64_t size;
    uint32_t align;
    char why[320];
    char text[RULES_TEXT];
} schema_draft_t;

/* A type that a field names: its size, its alignment and its kind. */
typedef struct {
    const char *name;
    enum bridge_kind kind;
    uint32_t size;
    uint32_t align;
    enum schema_kind as;
} schema_type_row_t;

uint32_t rules_below(schema_rng_t *g, uint32_t n);
void rules_put(schema_draft_t *d, const char *word);
void rules_say(schema_draft_t *d, const char *format, ...);
void rules_put_number(schema_draft_t *d, uint64_t value, bool below);
const char *rules_draw_name(schema_draft_t *d, char *out, uint32_t i);
const char *rules_shown(const char *name);
void rules_check_name(schema_draft_t *d, const char *name,
    const char *format);
void rules_check_twice(schema_draft_t *d);
void rules_check_type(schema_draft_t *d, const schema_type_row_t *t,
    const char *field);

const schema_type_row_t *rules_draw_type(schema_draft_t *d);
bool rules_find_type(void *ctx, const char *name, schema_named_t *named);
void rules_draw_struct(schema_draft_t *d);
void rules_draw_constants(schema_draft_t *d);
void rules_draw_olds(schema_draft_t *d);
bool rules_check_draft(schema_draft_t *d);

void schema_rules(char **words, int count);

#endif
