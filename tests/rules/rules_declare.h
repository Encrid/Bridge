/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_DECLARE_H
    #define TEST_RULES_DECLARE_H

    #include "rules_relay.h"

/*
** The declare rule loads modules that declare an enum pl:E<i>, a bitmask
** pl:B<i>, a struct pl:N<i> and a struct pl:C<i> with a field of each. A
** trial holds no fault, or 1 fault of the table of faults.
*/
constexpr uint32_t DECLARE_FAULTS = 6;
constexpr uint32_t DECLARE_FIELDS = 10;

enum declare_what : uint8_t {
    DECLARE_PRIM,
    DECLARE_NESTED,
    DECLARE_ENUM,
    DECLARE_BITS,
    DECLARE_LIST,
    DECLARE_TEXT,
    DECLARE_REF,
    DECLARE_UNKNOWN
};

typedef struct {
    char name[8];
    uint8_t prim;
    uint8_t count;
    enum declare_what what;
} declare_field_t;

typedef struct {
    declare_field_t f[DECLARE_FIELDS];
    uint32_t n;
} declare_struct_t;

typedef struct {
    const char *base;
    uint32_t size;
    char names[4][4];
    int64_t values[4];
    uint32_t n;
} declare_consts_t;

typedef struct {
    uint32_t size;
    uint32_t align;
    uint32_t at[DECLARE_FIELDS];
} declare_laid_t;

typedef struct {
    uint32_t id;
    uint32_t fault;
    uint32_t turn;
    declare_consts_t e;
    declare_consts_t b;
    declare_struct_t n;
    declare_struct_t c;
    uint32_t size;
    uint32_t align;
    char refusal[RELAY_TEXT];
} declare_trial_t;

extern const char *const DECLARE_FAULT_NAMES[DECLARE_FAULTS];

void declare_make(declare_trial_t *x, rules_rng_t *r);
void declare_spoil(declare_trial_t *x);
void declare_lay(const declare_trial_t *x, const declare_struct_t *s,
    declare_laid_t *l);
void declare_write_struct(const declare_trial_t *x, const declare_struct_t *s,
    char *out, size_t room);
void declare_write_consts(const declare_consts_t *c, char *out, size_t room);
void declare_plan(const declare_trial_t *x, plan_t *p);
bool declare_check(plan_world_t *w, const declare_trial_t *x,
    rules_try_t *t);

bool rules_declare(rules_try_t *t);
bool rules_found(rules_try_t *t);

#endif
