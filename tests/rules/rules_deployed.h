/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_DEPLOYED_H
    #define TEST_RULES_DEPLOYED_H

    #include "rules_kept.h"

/*
** The rule of the deployments: a seed draws a config that is good, and then
** 0, 1 or 2 faults of it, each at a limit or 1 past it. A config with no
** fault gives a world that runs. Each other one gives no world, and 1 record
** with the text of one of its faults, as docs/extern/bridge.h.md states it.
*/
constexpr uint32_t DEPLOYED_FAULTS = 2;
constexpr uint32_t DEPLOYED_RANGES = 4;
constexpr uint32_t DEPLOYED_PHASES = 3;

typedef struct {
    host_t h;
    rules_rng_t r;
    const char *phase[DEPLOYED_PHASES];
    bridge_order_t pairs[2];
    bridge_range_t ranges[DEPLOYED_RANGES];
    char says[DEPLOYED_FAULTS + 2][320];
    uint32_t count;
} deployed_t;

typedef void (*deployed_fault_fn_t)(deployed_t *d);

void deployed_say(deployed_t *d, const char *format, ...);
bool deployed_reach(rules_try_t *t);
uint32_t deployed_key_faults(const deployed_fault_fn_t **faults);
uint32_t deployed_budget_faults(const deployed_fault_fn_t **faults);
uint32_t deployed_list_faults(const deployed_fault_fn_t **faults);

#endif
