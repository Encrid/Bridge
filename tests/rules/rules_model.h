/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_MODEL_H
    #define TEST_RULES_MODEL_H

    #include "played.h"
    #include "rules_kept.h"

/*
** A model of a world: each entity by its turn, and what it holds. Turn 0 is
** the id 0, which holds the singletons. The model follows the calls that the
** module makes, as docs/extern/bridge_abi.h.md states them, and the rule
** holds the world against it.
*/
constexpr uint32_t MODEL_TYPES = 8;
constexpr uint32_t MODEL_FRAMES = 5;
constexpr uint32_t MODEL_ACTORS = 2;
constexpr uint32_t MODEL_CALLS = 14;
constexpr uint32_t MODEL_WATCHERS = 3;
constexpr uint32_t MODEL_TOLD = 256;
constexpr uint32_t MODEL_TABLES = 256;
constexpr uint32_t MODEL_EDITS = 10;
constexpr uint32_t MODEL_SYSTEMS = 3;
constexpr uint32_t MODEL_MORE = 66;
constexpr uint32_t MODEL_PLANNED = 96;

/* A read of the holders asks for the next life of an index: none may exist. */
static_assert(MODEL_PLANNED < PLAN_SPAWNS);

enum model_state : uint32_t {
    MODEL_DEAD,
    MODEL_ALIVE,
    MODEL_HUSK
};

typedef struct {
    const played_layout_t *l;
    enum bridge_storage storage;
    bool keep;
    bool skip;
    uint32_t type;
} model_type_t;

typedef struct {
    uint8_t bytes[PLAYED_SIZE];
    uint8_t items[PLAYED_ITEMS];
    uint32_t count;
    uint32_t room;
    bool on;
} model_value_t;

typedef struct {
    enum model_state state;
    uint32_t has;
    model_value_t v[MODEL_TYPES];
} model_entity_t;

typedef struct {
    uint32_t w[PLAYED_WORDS];
} model_call_t;

/*
** A trigger of an observer, with the value that the entity held. The
** entities that a cascade takes come in any order: they are loose.
*/
typedef struct {
    uint32_t e;
    uint32_t events;
    uint32_t held;
    uint32_t value;
    bool loose;
    bool fades;
} model_trigger_t;

typedef struct {
    enum bridge_event events;
    uint32_t terms;
    uint32_t type[2];
    enum bridge_oper oper[2];
    model_trigger_t told[MODEL_TOLD];
    uint32_t told_count;
    uint32_t told_from;
    bool off;
} model_watcher_t;

/* What a read of the holders gives, or a message. */
typedef struct {
    uint32_t arg[2];
} model_said_t;

/* A query of the host, or the terms of a system. */
typedef struct {
    uint32_t type[6];
    enum bridge_oper oper[6];
    uint32_t count;
} model_query_t;

typedef struct {
    plan_world_t w;
    plan_world_t peer;
    plan_t plan;
    model_type_t types[MODEL_TYPES];
    uint32_t type_count;
    model_watcher_t watchers[MODEL_WATCHERS];
    uint32_t watcher_count;
    model_query_t systems[MODEL_SYSTEMS];
    uint32_t system_count;
    bool skips[MODEL_SYSTEMS];
    bool alone[MODEL_ACTORS];
    model_call_t calls[MODEL_FRAMES][MODEL_ACTORS][MODEL_CALLS];
    uint32_t planned;
    uint32_t frame;
    uint64_t made[PLAYED_MADE];
    uint32_t count;
    uint32_t named;
    uint32_t spared;
    model_entity_t now[PLAYED_MADE];
    model_entity_t was[PLAYED_MADE];
    uint32_t attached[PLAYED_MADE];
    model_entity_t mid[PLAYED_MADE];
    uint32_t source[PLAYED_MADE];
    bool names_dead;
    uint32_t soon;
    bool early[PLAYED_MADE];
    bool dropped[PLAYED_MADE];
    bool doomed[PLAYED_MADE];
    uint32_t resized[PLAYED_MADE];
    uint32_t met[PLAYED_MADE];
    uint32_t met_count;
    uint32_t cascaded;
    uint32_t dark;
    uint32_t past;
    uint32_t again;
    uint32_t lost;
    model_said_t held[MODEL_TOLD];
    uint32_t held_count;
    model_said_t sent[MODEL_TOLD];
    uint32_t sent_count;
    uint32_t strays;
    uint32_t strays_most;
    uint32_t barred;
    uint32_t reached[PLAYED_CALLS + 1];
    bridge_budget_t most;
    bool resizes;
} model_t;

bool model_open(model_t *m, rules_rng_t *r, rules_try_t *t);
void model_draw_types(model_t *m, rules_rng_t *r);
void model_draw_watchers(model_t *m, rules_rng_t *r);
void model_draw_calls(model_t *m, rules_rng_t *r);
bool model_draw_call(model_t *m, rules_rng_t *r, uint32_t *w);
void model_put_value(const model_t *m, const uint32_t *w, uint8_t *to);
void model_draw_systems(model_t *m, rules_rng_t *r);
uint32_t model_draw_query(const model_t *m, rules_rng_t *r,
    model_query_t *q);

bool model_names(const model_t *m, const model_entity_t *x, uint32_t k,
    uint64_t id);
void model_hear_ids(uint64_t made[PLAYED_MADE], uint32_t *count);
void model_begin(model_t *m);
void model_call(model_t *m, const uint32_t *w);
void model_change(model_t *m, uint32_t e, const uint32_t *w);
void model_end(model_t *m);
void model_spawn(model_t *m);
void model_clone(model_t *m, const uint32_t *w);
void model_drop(model_t *m, uint32_t e);
uint32_t model_find(const model_t *m, uint64_t id);
void model_meet(model_t *m, uint32_t e);
void model_tell(model_t *m);
bool model_write(model_t *m, const char *identity, rules_rng_t *r,
    rules_try_t *t);

uint32_t model_get_set(const model_t *m, uint32_t e);
uint32_t model_get_turn(const model_t *m, uint64_t id);
bool model_is_value(const model_t *m, uint32_t e, uint32_t k, const void *at);

bool model_judge(const model_t *m, rules_try_t *t);
bool model_judge_sent(const model_t *m, bool gone, rules_try_t *t);
bool model_judge_tables(const model_t *m, rules_try_t *t);
bool model_judge_cells(const model_t *m, uint32_t k, rules_try_t *t);
bool model_passes(const model_t *m, const model_query_t *q, uint32_t e);
bool model_judge_systems(const model_t *m, rules_try_t *t);
bool model_judge_match(model_t *m, rules_rng_t *r, rules_try_t *t);
bool model_switch(model_t *m, rules_rng_t *r, rules_try_t *t);
bool model_judge_said(model_t *m, rules_try_t *t);
bool model_judge_told(model_t *m, uint32_t i, rules_try_t *t);
const plan_record_t *model_find_record(uint32_t *at, const char *text);

bool rules_model(rules_try_t *t);
bool rules_failing(rules_try_t *t);
bool rules_turned(rules_try_t *t);

#endif
