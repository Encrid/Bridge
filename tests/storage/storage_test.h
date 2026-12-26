/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_STORAGE_TEST_H
    #define TEST_STORAGE_TEST_H

    #include "inside.h"

constexpr uint32_t STORAGE_TEST_ROWS = 204'800;
constexpr uint32_t STORAGE_TEST_WEIGH_ROUNDS = 8;
constexpr uint32_t STORAGE_TEST_OPS = 10;
constexpr uint32_t STORAGE_TEST_MEASURE_ROUNDS = 6;

enum storage_test_end : int {
    STORAGE_TEST_DONE,
    STORAGE_TEST_FAILED
};

typedef struct {
    bridge_config_t cfg;
    bridge_world_t *w;
    const char *what;
    const char *more;
    uint32_t said[2];
    uint64_t called;
} storage_test_t;

typedef struct {
    const bridge_backend_t *backends;
    uint32_t backend_count;
    uint32_t threads;
    uint32_t tables;
    uint64_t columns;
    int64_t sparse_sets;
    int64_t direct_indexed;
    bool asks_columns;
    bool makes_world;
    bool validated;
    bool tracked;
    bool ranged;
    bool heaped;
} storage_test_room_t;

typedef struct {
    const char *name;
    enum storage_test_end (*run)(storage_test_t *t);
    const storage_test_room_t *room;
} storage_test_case_t;

typedef struct {
    const char *path;
    uint32_t bytes;
    uint32_t count;
} storage_test_carried_t;

typedef struct {
    const char *path;
    uint32_t share;
} storage_test_spread_t;

typedef struct {
    const char *phase;
    const char *what;
} storage_test_op_t;

typedef struct {
    uint64_t first[STORAGE_TEST_OPS];
    uint64_t best[STORAGE_TEST_OPS];
    uint64_t calls[STORAGE_TEST_OPS];
} storage_test_times_t;

typedef struct {
    uint64_t on;
    uint64_t off;
    uint64_t on_call;
    uint64_t off_call;
} storage_test_change_t;

void storage_test_hear(void *ud, const bridge_record_t *r);
void storage_test_hear_nothing(void *ud, const bridge_record_t *r);

void storage_test_hear_memory(void *ud, const bridge_record_t *r);

void storage_test_hear_counts(void *ud, const bridge_record_t *r);

bridge_artifact_t storage_test_state(const char *path, int64_t spawns,
    uint32_t spans, int64_t changes);

int storage_test_load(storage_test_t *t, const bridge_artifact_t *a);

int storage_test_reopen(storage_test_t *t, bridge_sink_fn_t sink,
    const bridge_artifact_t *a);

uint64_t storage_test_time_barrier(storage_test_t *t, const char *phase);

uint64_t storage_test_time_systems(storage_test_t *t, const char *phase);

uint32_t storage_test_get_rounds(const storage_test_t *t, uint32_t full);

uint64_t storage_test_time_least(storage_test_t *t, const char *phase,
    uint32_t rounds);

void storage_test_time_two(storage_test_t *t, const char *const *phases,
    uint64_t *least);

void storage_test_time_attach_detach(storage_test_t *t,
    storage_test_change_t *c);
void storage_test_time_give_take(storage_test_t *t, storage_test_change_t *c);

void storage_test_say_held(const bridge_world_t *w);

int storage_test_measure_tables(storage_test_t *t);
int storage_test_measure_stress(storage_test_t *t, uint32_t threads);
int storage_test_measure_schedule(storage_test_t *t);

const char *storage_test_name_timed(char *identity, size_t len, uint32_t i);
int storage_test_load_timed(bridge_world_t *w, uint32_t i);
int storage_test_make_timed(storage_test_t *t, uint32_t modules,
    uint32_t threads);

int storage_test_weigh_sets(storage_test_t *t);
int storage_test_weigh_toggles(storage_test_t *t);
int storage_test_weigh_direct(storage_test_t *t);
int storage_test_weigh_tags(storage_test_t *t);
int storage_test_weigh_single(storage_test_t *t);
int storage_test_weigh_switch(storage_test_t *t);

enum storage_test_end storage_test_call_guards(storage_test_t *t);
enum storage_test_end storage_test_go_deep(storage_test_t *t);
enum storage_test_end storage_test_grow_by_share(storage_test_t *t);
enum storage_test_end storage_test_grow_past(storage_test_t *t);
enum storage_test_end storage_test_config_bad_kind(storage_test_t *t);
enum storage_test_end storage_test_measure(storage_test_t *t);
enum storage_test_end storage_test_weigh(storage_test_t *t);
enum storage_test_end storage_test_take_baseline(storage_test_t *t);

enum storage_test_end storage_test_configure_live(storage_test_t *t);

#endif
