/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_ANSWERS_H
    #define TEST_RULES_ANSWERS_H

    #include "rules_plan.h"

/*
** The answers rule: the runs of 2 modules answer by a plan, and the host
** has the clock. The model of rules_answers_model.c gives each record that
** the sink gets, the count of the runs, and what bridge_run_phase gives.
*/
constexpr uint32_t ANSWERS_MODULES = 2;
constexpr uint32_t ANSWERS_AGENTS = 5;
constexpr uint32_t ANSWERS_SYSTEMS = 3;
constexpr uint32_t ANSWERS_TURNS = 12;
constexpr uint32_t ANSWERS_SAID = 64;

/*
** A system of a phase, or an observer. A far observer hears the entity of a
** third module leave its type, as that module goes.
*/
typedef struct {
    bool observer;
    bool far;
    uint32_t place;
    uint32_t phase;
    uint32_t what[ANSWERS_TURNS];
    uint32_t turns;
    uint32_t run;
    int64_t failures;
    uint64_t calls;
    bool said;
    uint64_t said_at;
    uint32_t held;
} answers_agent_t;

typedef struct {
    answers_agent_t a[ANSWERS_AGENTS];
    uint32_t count;
    int64_t most;
    bool fails;
    bool stopped;
    bool attaches;
    const answers_agent_t *reached;
} answers_module_t;

typedef struct {
    answers_module_t m[ANSWERS_MODULES];
    uint32_t order[ANSWERS_MODULES];
    int64_t gap;
    bool end;
    bool again;
    bool world_stopped;
    uint32_t holder;
    uint32_t held_again;
    uint32_t left_again;
    bool twins;
    bool third;
    uint32_t gone_late;
    uint32_t stopped_late;
    char said[ANSWERS_SAID][PLAN_LINE];
    uint32_t said_count;
    uint32_t ended;
    uint32_t failed;
} answers_model_t;

extern const char *const ANSWERS_ID[ANSWERS_MODULES];

uint64_t answers_clock(void *ud);
uint64_t answers_now(void);
void answers_advance(uint64_t nanos);
void answers_start(void);

void answers_run(answers_model_t *x, uint32_t phase);
void answers_hear(answers_model_t *x, uint32_t m);
void answers_hear_gone(answers_model_t *x);
int answers_result(answers_model_t *x);
void answers_refuse(answers_model_t *x);
void answers_repair(answers_model_t *x, uint32_t m, const char *what);
void answers_flush(answers_model_t *x, answers_module_t *m);

bool rules_answers(rules_try_t *t);

#endif
