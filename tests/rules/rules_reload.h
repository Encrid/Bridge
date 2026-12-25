/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_RELOAD_H
    #define TEST_RULES_RELOAD_H

    #include "rules_relay.h"

/*
** The reload rule reloads the module pl:a, which declares the types of the
** relay rule, over rows of pl:C that the host wrote, with 1 change at a time.
*/
constexpr uint32_t RELOAD_ROWS = 6;

typedef struct {
    plan_world_t w;
    relay_trial_t x;
    uint64_t ids[RELOAD_ROWS];
    uint8_t rows[RELOAD_ROWS][RELAY_ROOM];
    uint32_t count;
    uint32_t type;
    uint32_t reached[3];
    bool loaded;
} reload_world_t;

bool reload_refused(reload_world_t *s, const relay_types_t *t,
    const char *want, const char *when, rules_try_t *why);
int reload_load(reload_world_t *s, const relay_types_t *t,
    const char *const *losses, uint32_t loss_count);
bool reload_write_rows(reload_world_t *s, rules_rng_t *r);
bool reload_check_rows(reload_world_t *s, rules_try_t *t, const char *when);
bool reload_lose_nested(reload_world_t *s, rules_try_t *t, rules_rng_t *r);
bool reload_hold(reload_world_t *s, rules_try_t *t, rules_rng_t *r);
bool reload_state_loss(reload_world_t *s, rules_try_t *t, rules_rng_t *r);

bool rules_reload(rules_try_t *t);
bool rules_relisted(rules_try_t *t);

#endif
