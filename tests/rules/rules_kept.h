/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_KEPT_H
    #define TEST_RULES_KEPT_H

    #include "rules_plan.h"

/* The index of the first generation of an id. */
constexpr uint64_t KEPT_FIRST = 1ull << 32;

bool kept_fail(rules_try_t *t, const char *format, ...);

bool rules_clone(rules_try_t *t);
bool rules_memory(rules_try_t *t);
bool rules_systems(rules_try_t *t);
bool rules_ranges(rules_try_t *t);
bool rules_losses(rules_try_t *t);
bool rules_workers(rules_try_t *t);
bool rules_usage(rules_try_t *t);

#endif
