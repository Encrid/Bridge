/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_TERMS_H
    #define TEST_RULES_TERMS_H

    #include "rules_plan.h"

/*
** The terms rule: a system or an observer with random terms on types of
** each storage layout. The model of rules_terms_judge.c gives each fault of
** the statement. Bridge takes it exactly if there is none, and else says 1
** of them.
*/
constexpr uint32_t TERMS_TYPES = 10;
constexpr uint32_t TERMS_MOST = 8;
constexpr uint32_t TERMS_FAULTS = 64;

typedef struct {
    const char *desc;
    enum bridge_storage storage;
    uint32_t size;
    uint32_t align;
    uint32_t refs;
} terms_type_t;

typedef struct {
    uint32_t slot;
    uint32_t access;
    uint32_t oper;
    uint32_t field;
} terms_term_t;

/* A statement, and its faults: the kind is the format of the last one. */
typedef struct {
    uint32_t events;
    uint32_t idle;
    uint32_t run;
    terms_term_t term[TERMS_MOST + 1];
    uint32_t count;
    bool tracked;
    const char *kind;
    char fault[TERMS_FAULTS][256];
    uint32_t fault_count;
} terms_t;

extern const terms_type_t TERMS_TYPE[TERMS_TYPES];

void terms_judge(terms_t *x);

bool rules_terms(rules_try_t *t);

#endif
