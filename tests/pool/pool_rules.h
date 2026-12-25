/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_TESTS_POOL_RULES_H
    #define BRIDGE_TESTS_POOL_RULES_H

    #include <stdatomic.h>

    #include "pool_test.h"

constexpr uint32_t RULES_JOBS = 16;
constexpr uint32_t RULES_WORKERS = 5;

/* What is wrong on purpose, for a false row. */
typedef enum {
    WRONG_NOTHING, WRONG_TWICE, WRONG_FREE, WRONG_SHORT, WRONG_REFUSED, WRONG_AWAKE,
    WRONGS
} pool_wrong_t;

struct pool_play;

typedef struct {
    struct pool_play *play;
    os_event_t *met;
    uint32_t spins;
    bool pinned;
    bool meets;
    bool came;
    atomic_uint runs;
    atomic_uint ends;
    bool on_caller;
    uint32_t turn;
} pool_step_t;

typedef struct pool_play {
    uint64_t seed;
    pool_wrong_t wrong;
    bool quiet;
    uint32_t workers;
    uint32_t count;
    uint32_t meeting;
    uint32_t rounds;
    bool idle;
    pool_step_t jobs[RULES_JOBS];
    atomic_uint arrived;
    atomic_uint turns;
} pool_play_t;

bool pool_rules_is_caller(void);
bool pool_rules_play(pool_play_t *y);
void pool_rules(char **words, int count);

#endif
