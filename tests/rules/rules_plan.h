/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_PLAN_H
    #define TEST_RULES_PLAN_H

    #include "rules.h"

/*
** A world of the module planned, which declares what its settings plan: a
** list "plan" of texts, one statement each.
** - t <kind> <storage> <size> <align> <name> <descriptor>: a kind plus 8
**   states BRIDGE_ON_DESTROY_KEEP.
** - s <phase> <terms> <before> <changes>: the system sa, sb, ... in order,
**   which says "ran" with the rows that its query walks, at its place.
** - o <events> <terms> <before> <changes> <attach>: the observer oa, ob,
**   ... in order, which says "told <k>" for each trigger, "removed <k>"
**   with the mask and the first 4 bytes of a removed value, and attaches
**   the type of attach, zero, to each entity that entered it.
** - x <phase> <type> <drops> <answer>: a system in order, exclusive, and
**   skipped with no row of its type. It says "ran" with its rows, destroys
**   them if drops is 1, and answers 0, a failure of 3 (1), BRIDGE_END (2) or
**   BRIDGE_AGAIN (3).
** - p <on_unload>: the policy of the types that the next lines declare.
** - f <name>: finds a type, as api->find does.
** A list is "-", or numbers that a comma parts. A term is
** <type>.<access>.<operator>. A type, a system and an observer are each
** named by their place in the plan.
*/
constexpr uint32_t PLAN_LINES = 24;
constexpr uint32_t PLAN_LINE = 320;
constexpr uint32_t PLAN_HEARD = 512;

typedef struct {
    char text[PLAN_LINE];
    char system[40];
    char identity[40];
    uint32_t arg[2];
    uint32_t place;
    uint32_t barriers;
    uint8_t level;
} plan_record_t;

typedef struct {
    plan_record_t r[PLAN_HEARD];
    uint32_t count;
    char error[PLAN_LINE];
} plan_heard_t;

typedef struct {
    char lines[PLAN_LINES][PLAN_LINE];
    uint32_t count;
} plan_t;

typedef struct {
    const char *identity;
    const char *file;
    const char *const *grants;
    uint32_t grant_count;
    const char *const *losses;
    uint32_t loss_count;
    int64_t failures;
    bool reload;
} plan_module_t;

/*
** A wide world has sparse sets, direct-indexed types, references and, if not
** untracked, stamps.
*/
typedef struct {
    host_t h;
    void (*set)(host_t *h, void *ud);
    void *ud;
    const bridge_order_t *order;
    uint32_t order_count;
    uint32_t passes;
    uint64_t columns;
    int64_t sets;
    bool wide;
    bool untracked;
} plan_world_t;

extern plan_heard_t plan_heard;

int plan_open(plan_world_t *p);
void plan_close(plan_world_t *p);
int plan_load(plan_world_t *p, const plan_t *plan, const plan_module_t *m);
uint32_t plan_find_type(bridge_world_t *w, const char *name);

void plan_add(plan_t *p, const char *format, ...);
void plan_hear(void *ud, const bridge_record_t *r);
void plan_forget(void);
bool plan_said(const char *text);
uint32_t plan_count_said(const char *text, const char *identity);

#endif
