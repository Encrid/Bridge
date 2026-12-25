/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_RULES_CUTS_H
    #define TEST_RULES_CUTS_H

    #include "rules.h"

/* A cut of src/bridge/bridge_cuts.def, and the run that must notice it. */
typedef struct {
    const char *cut;
    const char *words;
} cuts_entry_t;

uint32_t cuts_list(const cuts_entry_t **cuts);

bool rules_cuts(rules_try_t *t);
bool rules_guarded(rules_try_t *t);
bool rules_fenced(rules_try_t *t);

#endif
