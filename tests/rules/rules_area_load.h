/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_AREA_LOAD_H
    #define TEST_RULES_AREA_LOAD_H

    #include "rules.h"

constexpr uint32_t RAL_MOST = 8;
constexpr uint32_t RAL_REACHED = 64;

typedef struct {
    const char *identity;
    enum bridge_state state;
} ral_module_t;

void ral_init(host_t *h);
bool ral_create(host_t *h, rules_try_t *t);
void ral_close(host_t *h);

/* Judges the lines that a module writes in its ring with faults. */
bool ral_try_broken(rules_rng_t *r, rules_try_t *t);

void ral_state(bridge_artifact_t *a, const char *identity, const char *file);
int ral_frame(bridge_world_t *w);

void ral_forget(void);
uint32_t ral_count(const char *identity, const char *text);
const char *ral_find(const char *identity, const char *text);
uint32_t ral_logs(const char *identity, const char *text, uint32_t at,
    uint32_t arg[2]);
const char *ral_last_error(void);

bool ral_why(rules_try_t *t, const char *format, ...);
bool ral_list(bridge_world_t *w, const ral_module_t *want, uint32_t count,
    rules_try_t *t);
void ral_reach(const char *rule, rules_try_t *t, const char *const *names,
    const uint32_t *counts, uint32_t count);

bool rules_fail(rules_try_t *t);
bool rules_load(rules_try_t *t);
bool rules_alloc(rules_try_t *t);
bool rules_revive(rules_try_t *t);
bool rules_share(rules_try_t *t);
bool rules_churn(rules_try_t *t);
bool rules_unload_policy(rules_try_t *t);
bool rules_unload_held(rules_try_t *t);
bool rules_destroy(rules_try_t *t);
bool rules_budget(rules_try_t *t);
bool rules_reach(rules_try_t *t);
bool rules_ring(rules_try_t *t);
bool rules_columns(rules_try_t *t);

#endif
