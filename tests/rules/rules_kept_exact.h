/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_KEPT_EXACT_H
    #define TEST_RULES_KEPT_EXACT_H

    #include "rules_plan.h"

/* The worlds of tests/rules/rules_kept_exact.c, which the part changes opens. */
bool kept_exact(rules_rng_t *r, rules_try_t *t);

/* The world of tests/rules/rules_kept_orphaned.c, for the part returned. */
bool kept_orphaned(rules_rng_t *r, rules_try_t *t);

/* The worlds of tests/rules/rules_kept_misstated.c, for the part forged. */
bool kept_misstated(rules_try_t *t);

/* The world of tests/rules/rules_kept_rounds.c, for the part workers. */
bool kept_rounds(rules_rng_t *r, rules_try_t *t);

/* The world of tests/rules/rules_kept_vast.c, for the part changes. */
bool kept_vast(rules_rng_t *r, rules_try_t *t);

#endif
