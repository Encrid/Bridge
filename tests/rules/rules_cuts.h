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

/*
** The seeds of cuts, guarded and fenced: 1 for each cut of the table, and 1 for
** each part but these 3. The tables claim that no row is left out.
*/
constexpr uint32_t CUTS_COUNT = 323;
constexpr uint32_t GUARDED_PARTS = 24;
constexpr uint32_t FENCED_PARTS = 76;

uint32_t cuts_list(const cuts_entry_t **cuts);

bool rules_cuts(rules_try_t *t);
bool rules_guarded(rules_try_t *t);
bool rules_fenced(rules_try_t *t);

#endif
