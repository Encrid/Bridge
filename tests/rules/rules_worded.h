/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_WORDED_H
    #define TEST_RULES_WORDED_H

    #include "rules_kept.h"

/*
** The rule of the text of a descriptor, by *The type set* and *Messages* of
** docs/extern/bridge_schema.h.md. A trial writes a descriptor of the grammar
** as words, with any space between them. Then 1 word is wrong, or a number or
** a name breaks a limit, or it is a good text of another size than its module
** states. So each load is refused, and the model gives the text of it.
*/
constexpr uint32_t WORDED_TOKENS = 96;
constexpr uint32_t WORDED_WORD = 72;
constexpr uint32_t WORDED_FIELDS = 3;
constexpr uint32_t WORDED_CONSTS = 4;
constexpr uint32_t WORDED_OLDS = 2;
constexpr uint32_t WORDED_TYPES = 21;
constexpr uint32_t WORDED_PLAIN = 12;
constexpr uint32_t WORDED_ITEMS = 17;
constexpr uint32_t WORDED_BIG = 15;
constexpr uint32_t WORDED_ODD = 16;
constexpr uint32_t WORDED_NAME_MOST = 63;
constexpr uint64_t WORDED_MOST = 4294967287;

/* The place of a word in the grammar. */
enum worded_role : uint32_t {
    W_OPEN,
    W_TYPE,
    W_NAME,
    W_LENGTH,
    W_BRACKET,
    W_ENDS,
    W_LIST_ENDS,
    W_FORM,
    W_ITEM,
    W_ROOM,
    W_WAS,
    W_WAS_OPEN,
    W_RENAMED,
    W_OLD,
    W_OLDER,
    W_BASE,
    W_CONSTS,
    W_CONSTANT,
    W_EQUALS,
    W_VALUE,
    W_NEXT,
    W_AFTER,
    W_ROLES
};

/* What a trial breaks past the roles of the words. */
enum worded_break : uint32_t {
    B_NONE = W_ROLES,
    B_EMPTY,
    B_TWICE,
    B_LENGTH,
    B_PADS,
    B_ROOM,
    B_BYTES,
    B_NUMBER,
    B_COUNTS,
    B_OLD_NOW,
    B_OLD_TWICE,
    B_KINDS
};

typedef struct {
    char text[WORDED_WORD];
    enum worded_role role;
    uint32_t at;
} worded_token_t;

typedef struct {
    const char *name;
    uint32_t size;
    uint32_t align;
} worded_type_t;

/* A field, with the text of its length, and what that is, or of its room. */
typedef struct {
    char name[WORDED_WORD];
    uint32_t type;
    bool array;
    bool list;
    char digits[WORDED_WORD];
    uint64_t count;
    char olds[WORDED_OLDS][WORDED_WORD];
    uint32_t old_count;
} worded_field_t;

/*
** A constant. Its value is that of its text, below zero if low. After the
** last one that its integer holds, no constant can count up.
*/
typedef struct {
    char name[WORDED_WORD];
    char digits[WORDED_WORD];
    bool stated;
    bool low;
    bool over;
    bool last;
    uint64_t value;
} worded_const_t;

typedef struct {
    uint32_t kind;
    uint32_t breaks;
    uint32_t turn;
    worded_field_t f[WORDED_FIELDS];
    uint32_t fields;
    bool was;
    uint32_t base;
    worded_const_t c[WORDED_CONSTS];
    uint32_t consts;
    worded_token_t k[WORDED_TOKENS];
    uint32_t n;
    char text[PLAN_LINE];
    char want[PLAN_LINE];
} worded_t;

extern const worded_type_t WORDED_TYPE[WORDED_TYPES];

void worded_draw(worded_t *w, rules_rng_t *r, uint32_t breaks);
void worded_write(worded_t *w, rules_rng_t *r);
bool worded_spoil(worded_t *w, rules_rng_t *r);
void worded_join(worded_t *w, rules_rng_t *r);
bool worded_judge(worded_t *w);
bool worded_is_name(const char *word);
void worded_say(worded_t *w, const char *format, const char *word,
    const char *field);

bool rules_worded(rules_try_t *t);

#endif
