/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_SCHEDULE_H
    #define TEST_RULES_SCHEDULE_H

    #include "rules_plan.h"

/*
** The rules of the scheduler, the queries, the observers and the triggers.
** Each world loads the module planned as pa:one, and planned-two as pb:two,
** which declare types pa:T<k> of 4 bytes, { uint32_t v; }.
*/
constexpr uint32_t TELL_ENTITIES = 8;
constexpr uint32_t TELL_KINDS = 4;

typedef struct {
    uint64_t ids[TELL_ENTITIES];
    bool alive[TELL_ENTITIES];
    bool has[TELL_ENTITIES][2];
    uint32_t value[TELL_ENTITIES][2];
    bool was[TELL_ENTITIES][2];
    uint32_t held[TELL_ENTITIES][2];
    bool attached[TELL_ENTITIES][2];
    bool touched[TELL_ENTITIES];
    uint32_t terms;
    uint32_t reached[TELL_KINDS];
    bool off;
} tell_world_t;

constexpr uint32_t MATCH_TYPES = 4;
constexpr uint32_t MATCH_SYSTEMS = 3;
constexpr uint32_t MATCH_ENTITIES = 12;

typedef struct {
    uint8_t and_mask[MATCH_SYSTEMS];
    uint8_t not_mask[MATCH_SYSTEMS];
    uint8_t carry[MATCH_ENTITIES];
    uint64_t ids[MATCH_ENTITIES];
    uint32_t excluded;
} match_world_t;

void schedule_add_types(plan_t *p, const char *ns, uint32_t count);
bool schedule_open(plan_world_t *w, const plan_t *p, rules_try_t *t);
uint32_t schedule_place(const char *identity, const char *system);
bool schedule_attach(plan_world_t *w, const uint64_t *ids, uint32_t count,
    uint32_t type);

void match_plan(match_world_t *s, plan_t *p, rules_rng_t *r);
bool match_carry(plan_world_t *w, match_world_t *s, rules_rng_t *r);
bool rules_match_aim(rules_rng_t *r, rules_try_t *t);

typedef struct {
    enum bridge_edit_kind kind;
    uint32_t e;
    uint32_t type;
    uint32_t value;
} tell_edit_t;

void tell_begin(tell_world_t *s);
void tell_apply(tell_world_t *s, const tell_edit_t *x);
uint32_t tell_get_owed(const tell_world_t *s, uint32_t e);
uint32_t tell_make_step(tell_world_t *s, uint32_t step, tell_edit_t *x,
    rules_rng_t *r);

bool rules_match(rules_try_t *t);
bool rules_tell(rules_try_t *t);
bool rules_chain(rules_try_t *t);
bool rules_order(rules_try_t *t);
bool rules_own(rules_try_t *t);
bool rules_pairs(rules_try_t *t);
bool rules_phase(rules_try_t *t);
bool rules_gone(rules_try_t *t);

#endif
