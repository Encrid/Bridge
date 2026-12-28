/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_LEVELS_H
    #define TEST_RULES_LEVELS_H

    #include "rules_plan.h"

/*
** The levels rule: 3 modules load, reload and unload, and the host sets
** pairs. The model of rules_levels_judge.c has 1 matrix for each phase, and
** gives the refusal, or the order in which the systems run.
*/
constexpr uint32_t LEVELS_MODULES = 3;
constexpr uint32_t LEVELS_OWN = 7;
constexpr uint32_t LEVELS_TERMS = 2;
constexpr uint32_t LEVELS_TYPES = 5;
constexpr uint32_t LEVELS_PAIRS = 24;
constexpr uint32_t LEVELS_PHASES = 3;
constexpr uint32_t LEVELS_NAMES = LEVELS_MODULES * LEVELS_OWN + 1;

/* A system, or an observer if its phase is the last one. */
typedef struct {
    uint32_t name;
    uint32_t phase;
    bool alone;
    uint32_t terms;
    uint32_t type[LEVELS_TERMS];
    uint32_t access[LEVELS_TERMS];
    enum bridge_oper oper[LEVELS_TERMS];
    uint32_t changes;
    uint32_t before;
} levels_system_t;

typedef struct {
    levels_system_t s[LEVELS_OWN];
    uint32_t count;
} levels_module_t;

typedef struct {
    uint32_t pair[LEVELS_PAIRS][2];
    uint32_t count;
} levels_pairs_t;

/*
** The modules that run, in the order of their systems. A module whose reload
** was refused is stopped: its next load is a reload too.
*/
typedef struct {
    levels_module_t m[LEVELS_MODULES];
    bool stopped[LEVELS_MODULES];
    uint32_t order[LEVELS_MODULES];
    uint32_t loaded;
    levels_pairs_t pairs;
} levels_state_t;

/* A refusal: its text, and the systems that the record of a cycle can name. */
typedef struct {
    char text[320];
    bool cycle;
    bool in[LEVELS_NAMES];
} levels_refusal_t;

extern const char *const LEVELS_ID[LEVELS_MODULES];

const char *levels_name(uint32_t name);
void levels_draw_module(levels_module_t *m, uint32_t which, rules_rng_t *r);
void levels_draw_pairs(levels_pairs_t *p, const levels_state_t *s,
    rules_rng_t *r);

/*
** The pairs of the world without the first pair from the number from that 2 of
** its systems need. The answer is false if it needs none.
*/
bool levels_drop_pair(levels_pairs_t *p, const levels_state_t *s,
    uint32_t from);
void levels_plan(const levels_module_t *m, plan_t *p);

bool levels_judge_pairs(const levels_pairs_t *p, levels_refusal_t *no);
bool levels_judge(const levels_state_t *s, levels_refusal_t *no);
uint32_t levels_sort(const levels_state_t *s, uint32_t phase,
    uint32_t *names, uint32_t *ticks, uint32_t *level);

bool rules_levels(rules_try_t *t);

#endif
