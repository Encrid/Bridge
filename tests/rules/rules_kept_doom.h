/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_KEPT_DOOM_H
    #define TEST_RULES_KEPT_DOOM_H

    #include "rules_kept.h"

constexpr uint32_t DOOM_ENTITIES = 10;
constexpr uint32_t DOOM_TYPES = 3;

enum doom_state {
    DOOM_ALIVE,
    DOOM_HUSK,
    DOOM_DEAD
};

/*
** A value of doom_t names 2 entities: field 0 clears and field 1 cascades.
** A name is the place of an entity plus 1, and 0 for none. A destroy removes
** types 0 and 2, and keeps type 1. A world that lacks room has 1 table for the
** entities of types 0 and 1, and 1 for each filler. So no such entity becomes a
** husk while the fillers live, and it stays. Type 2 takes no table there.
*/
typedef struct {
    plan_world_t w;
    plan_world_t peer;
    uint64_t ids[DOOM_ENTITIES];
    uint64_t fillers[2];
    uint32_t types[DOOM_TYPES];
    bool has[DOOM_ENTITIES][DOOM_TYPES];
    uint32_t names[DOOM_ENTITIES][DOOM_TYPES][2];
    enum doom_state state[DOOM_ENTITIES];
    enum doom_state before[DOOM_ENTITIES];
    uint32_t husks;
    uint32_t spoilt;
    bool lacks;
    bool lags;
} doom_t;

extern const char doom_module[];

bool doom_open(doom_t *s, rules_rng_t *r, rules_try_t *t);
bool doom_spoil(doom_t *s, const bridge_edit_t *edits, uint32_t count,
    rules_try_t *t);
bool doom_keep(const doom_t *s, rules_try_t *t);
bool doom_reload(doom_t *s, bool grows, uint32_t *late, rules_try_t *t);
bool doom_judge(const doom_t *s, rules_try_t *t);
bool doom_unload(rules_rng_t *r, uint32_t *doomed, rules_try_t *t);

#endif
