/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_LISTED_H
    #define TEST_RULES_LISTED_H

    #include "rules_kept.h"

/*
** The rule of the lists: modules load, reload and unload in a random order,
** and the host turns systems off and on, and sets the function of the trace.
** The model holds the list of the modules and the list of the systems, by
** *Listing what runs* and *Turning a system off* of
** docs/extern/bridge.h.md. After each step each function that lists gives
** the whole count, the first items and no byte after them, and a frame calls
** exactly the systems that are on. The name that a trace gives of a system
** stays at its place until its module unloads or reloads: *bridge_trace_t*.
** Each type has the declaration that its module stated, at its place by name.
*/
constexpr uint32_t LISTED_MODULES = 3;
constexpr uint32_t LISTED_SYSTEMS = 3;
constexpr uint32_t LISTED_OWN = 2 * LISTED_SYSTEMS;
constexpr uint32_t LISTED_MOST = LISTED_MODULES * LISTED_OWN;
constexpr uint32_t LISTED_STEPS = 24;
constexpr uint32_t LISTED_TERMS = 3;
constexpr uint32_t LISTED_TYPES = 5;

/* The types of each module: a value, 2 references, a message, a tag, an enum. */
enum listed_type { LISTED_VALUE, LISTED_LINK, LISTED_NEWS, LISTED_MARK,
    LISTED_ENUM };

typedef struct {
    enum bridge_kind kind;
    enum bridge_storage storage;
    uint32_t size;
    uint32_t align;
    const char *desc;
    bool keeps;
    bool skips;
} listed_stated_t;

typedef struct {
    uint32_t type;
    uint32_t access;
    uint32_t oper;
    uint32_t field;
} listed_term_t;

typedef struct {
    uint32_t module;
    uint32_t slot;
    uint32_t phase;
    uint32_t before;
    uint32_t events;
    uint32_t terms;
    listed_term_t term[LISTED_TERMS];
    uint64_t calls;
    bool observer;
    bool off;
} listed_system_t;

/* A name of the trace: where it was at the first step, and its bytes. */
typedef struct {
    const char *at;
    char text[24];
    uint32_t len;
    uint32_t module;
} listed_name_t;

typedef struct {
    plan_world_t w;
    rules_rng_t r;
    listed_system_t s[2 * LISTED_MOST];
    uint32_t count;
    uint32_t modules[LISTED_MODULES];
    uint32_t module_count;
    uint32_t heard[2];
    uint32_t hears;
    listed_name_t names[LISTED_MOST];
    uint32_t name_count;
    uint32_t moved;
    bool stopped;
    bool deaf;
    bool still;
    bool writes;
} listed_t;

extern const char *const LISTED_NAMES[LISTED_MODULES];
extern const listed_stated_t LISTED_TYPE[LISTED_TYPES];

bool listed_judge(listed_t *l, rules_try_t *t);
bool listed_judge_types(listed_t *l, rules_try_t *t);

#endif
