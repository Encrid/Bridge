/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_FILTERED_H
    #define TEST_RULES_FILTERED_H

    #include "rules_kept.h"

constexpr uint32_t FILTERED_TYPES = 4;
constexpr uint32_t FILTERED_TERMS = 3;
constexpr uint32_t FILTERED_MASKS = 1u << FILTERED_TYPES;
constexpr uint32_t FILTERED_ENTITIES = 10;
constexpr uint32_t FILTERED_ROOM = 160;
constexpr uint32_t FILTERED_SYSTEMS = 4;

typedef struct {
    uint32_t type;
    enum bridge_access access;
    enum bridge_oper oper;
} filtered_term_t;

/*
** A system of the plan. One that adds a type, or a clone, runs alone. The run before is at
** a step of the model, and at a tick of the world, counted in 64 bits.
*/
typedef struct {
    uint32_t phase;
    uint32_t count;
    filtered_term_t term[FILTERED_TERMS];
    bool adds;
    bool copies;
    uint32_t add;
    uint32_t index;
    bool off;
    bool ran;
    uint64_t seen;
    uint64_t tick;
} filtered_system_t;

/*
** The world: the types of each entity, the clones after the others, and the step at which each column of
** the table of a set of types changed. A table with no row has no mark.
*/
typedef struct {
    plan_world_t w;
    plan_t plan;
    filtered_system_t s[FILTERED_SYSTEMS];
    uint32_t count;
    uint32_t types[FILTERED_TYPES];
    uint64_t ids[FILTERED_ROOM];
    uint32_t has[FILTERED_ROOM];
    bool on[FILTERED_ROOM];
    uint64_t mark[FILTERED_MASKS][FILTERED_TYPES];
    uint64_t now;
    uint64_t tick;
    uint32_t heard;
    uint32_t copied;
} filtered_t;

uint32_t filtered_count(const filtered_t *f, uint32_t mask);
void filtered_draw(filtered_t *f, rules_rng_t *r);
void filtered_give(filtered_t *f, uint32_t e, uint32_t k);
void filtered_move(filtered_t *f, uint32_t e, uint32_t to);
bool filtered_rest(rules_try_t *t);
bool filtered_judge(filtered_t *f, uint32_t phase, rules_try_t *t);

#endif
