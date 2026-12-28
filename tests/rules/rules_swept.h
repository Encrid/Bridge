/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_SWEPT_H
    #define TEST_RULES_SWEPT_H

    #include "rules_kept.h"

/*
** The rule of the refused resources: a seed takes 1 call of the host and 1
** function of the system, and refuses each call of that function in turn.
** The call of the host then works, or it says what had no memory. A refused
** one leaves the world as it was: after a frame it equals its twin, which
** did not make the call. Then the same call works, and the world equals the
** twin that made it 1 time.
*/
enum swept_call {
    SWEPT_CREATE, SWEPT_LOAD, SWEPT_RELOAD, SWEPT_RELOAD_BOTH, SWEPT_ORDER,
    SWEPT_IMAGE, SWEPT_DELTA, SWEPT_SEED, SWEPT_SPAWN_AT, SWEPT_WRITE,
    SWEPT_TAKE, SWEPT_RELAY, SWEPT_UNLOAD, SWEPT_TAKE_FIRST, SWEPT_CALLS
};

constexpr uint32_t SWEPT_ENTITIES = 5;

/* The world of a trial, and the bytes that a call of it takes. */
typedef struct {
    plan_world_t w;
    enum swept_call call;
    uint64_t draw;
    int64_t tick;
    rules_bytes_t image;
    rules_bytes_t delta;
    rules_bytes_t other;
    uint64_t ids[2 * SWEPT_ENTITIES];
    uint8_t relayed[64];
} swept_t;

extern const char *const SWEPT_NAMES[SWEPT_CALLS];

bool swept_peer(swept_t *s, rules_try_t *t);
bool swept_open(swept_t *s, const swept_t *peer, rules_try_t *t);
int swept_do(swept_t *s);
bool swept_after(swept_t *s, bool did, rules_try_t *t);
bool swept_marks_anew(swept_t *s, rules_try_t *t);
void swept_drop(swept_t *s);

#endif
