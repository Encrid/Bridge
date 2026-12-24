/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_KEPT_HANDOVER_H
    #define TEST_RULES_KEPT_HANDOVER_H

    #include "../modules/handover_settings.h"
    #include "rules_kept.h"

constexpr uint32_t HANDOVER_IDS = 256;
constexpr uint32_t HANDOVER_SPAWNS = 64;

/* What an entity holds that is a copy of an entity that died before it. */
constexpr uint32_t HANDOVER_EMPTY = UINT32_MAX;

/*
** A world of the module handover, and what its lines say of each index: the
** entity and its value, or 0 for one that is dead.
*/
typedef struct {
    plan_world_t w;
    int64_t given[HANDOVER_SETTINGS];
    bool plain;
    bool missing;
    uint32_t type;
    uint32_t value[HANDOVER_IDS];
    uint32_t source[HANDOVER_IDS];
    uint64_t ids[HANDOVER_IDS];
} handover_t;

/* Loads the module, or reloads it, with the settings of given. */
int handover_load(handover_t *s, bool reload);

/* Takes what the lines say since the last call, with the copies or not. */
void handover_learn(handover_t *s, bool copies);

/* Each entity of the lines has its value, with more added, or is dead. */
bool handover_judge(const handover_t *s, uint32_t more, const char *when,
    rules_try_t *t);

/* The world takes its own image, and gives the same bytes again. */
bool handover_retake(handover_t *s, const char *when, rules_try_t *t);

bool rules_cells(rules_try_t *t);
bool rules_heard(rules_try_t *t);
bool rules_reclone(rules_try_t *t);
bool rules_refail(rules_try_t *t);

#endif
