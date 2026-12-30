/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_WORD_H
    #define TEST_RULES_WORD_H

    #include "rules_abi.h"

/*
** The types that a call can name, in the order of their slots: the first 2
** are always there, each other one when the call asks it.
*/
enum word_type : uint32_t {
    WORD_POS,
    WORD_FLAG,
    WORD_LIST,
    WORD_REF,
    WORD_NOTE,
    WORD_TICK,
    WORD_SET,
    WORD_ONE,
    WORD_DIRECT,
    WORD_MUTE,
    WORD_TYPES
};

/*
** What a spoilt word becomes: its numbers are a and b of the fault. A word
** of WORD_FROM is a in half of the seeds, and WORD_PAST is a slot from the
** first one that the module did not declare.
*/
enum word_bad : uint32_t {
    WORD_IS,
    WORD_FROM,
    WORD_PAST,
    WORD_OUT,
    WORD_ODD,
    WORD_SLOT,
    WORD_NAMED,
    WORD_SAME
};

/* Where the word is: in the last call, or in 1 of its blobs. */
enum word_place : uint32_t {
    WORD_CALL,
    WORD_TERM,
    WORD_BLOB,
    WORD_CHANGES,
    WORD_SPAWNS
};

typedef struct {
    abi_plan_t p;
    uint32_t slot[WORD_TYPES];
    char sub[16];
    uint32_t terms;
    uint32_t blob;
} word_plan_t;

typedef void (*word_make_fn_t)(word_plan_t *q, rules_rng_t *r);

/*
** A fault of 1 word of the last call that make plans. In the text, $n is
** the name of the type, $s the one of the system or observer, $v the word,
** and * any text. A text with bare is of a world with a budget of none.
*/
typedef struct {
    const char *name;
    word_make_fn_t make;
    enum word_place place;
    uint32_t word;
    enum word_bad bad;
    uint32_t a;
    uint32_t b;
    const char *with;
    const char *text;
    bool bare;
} word_fault_t;

uint32_t word_faults(const word_fault_t **faults);
uint32_t word_faults_act(const word_fault_t **faults);
void word_base(word_plan_t *q, rules_rng_t *r, uint32_t types);
void word_add(word_plan_t *q, uint32_t when, const int64_t *words,
    uint32_t count);

void word_make_struct(word_plan_t *q, rules_rng_t *r);
void word_make_nested(word_plan_t *q, rules_rng_t *r);
void word_make_tag(word_plan_t *q, rules_rng_t *r);
void word_make_kinds(word_plan_t *q, rules_rng_t *r);
void word_make_again(word_plan_t *q, rules_rng_t *r);
void word_make_message(word_plan_t *q, rules_rng_t *r);
void word_make_set(word_plan_t *q, rules_rng_t *r);
void word_make_direct(word_plan_t *q, rules_rng_t *r);
void word_make_text(word_plan_t *q, rules_rng_t *r);
void word_make_cascade(word_plan_t *q, rules_rng_t *r);
void word_make_link(word_plan_t *q, rules_rng_t *r);
void word_make_system(word_plan_t *q, rules_rng_t *r);
void word_make_alone(word_plan_t *q, rules_rng_t *r);
void word_make_second(word_plan_t *q, rules_rng_t *r);
void word_make_skip(word_plan_t *q, rules_rng_t *r);
void word_make_group(word_plan_t *q, rules_rng_t *r);
void word_make_changed(word_plan_t *q, rules_rng_t *r);
void word_make_target(word_plan_t *q, rules_rng_t *r);
void word_make_follow(word_plan_t *q, rules_rng_t *r);
void word_make_termless(word_plan_t *q, rules_rng_t *r);
void word_make_observer(word_plan_t *q, rules_rng_t *r);
void word_make_hearer(word_plan_t *q, rules_rng_t *r);

void word_make_attach(word_plan_t *q, rules_rng_t *r);
void word_make_items(word_plan_t *q, rules_rng_t *r);
void word_make_detach(word_plan_t *q, rules_rng_t *r);
void word_make_destroy(word_plan_t *q, rules_rng_t *r);
void word_make_send(word_plan_t *q, rules_rng_t *r);
void word_make_tick(word_plan_t *q, rules_rng_t *r);
void word_make_clone(word_plan_t *q, rules_rng_t *r);
void word_make_copies(word_plan_t *q, rules_rng_t *r);
void word_make_spawns(word_plan_t *q, rules_rng_t *r);
void word_make_copy(word_plan_t *q, rules_rng_t *r);
void word_make_resize(word_plan_t *q, rules_rng_t *r);
void word_make_holders(word_plan_t *q, rules_rng_t *r);
void word_make_unheld(word_plan_t *q, rules_rng_t *r);
void word_make_queued(word_plan_t *q, rules_rng_t *r);
void word_make_describe(word_plan_t *q, rules_rng_t *r);
void word_make_find(word_plan_t *q, rules_rng_t *r);

bool rules_word(rules_try_t *t);

#endif
