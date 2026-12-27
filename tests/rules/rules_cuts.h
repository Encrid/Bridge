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
** The seeds of guarded and fenced: 1 for each part but these 2 and the shares.
** The table of the cuts goes in shares, and the rule of a share is a case of its
** own: row n is in the share n % CUTS_SHARES. So a new row is in 1 of them, and
** no case is long. The tables claim that no row is left out.
*/
constexpr uint32_t CUTS_COUNT = 323;
constexpr uint32_t CUTS_SHARES = 3;
constexpr uint32_t CUTS_FIRST = (CUTS_COUNT + 2) / CUTS_SHARES;
constexpr uint32_t CUTS_SECOND = (CUTS_COUNT + 1) / CUTS_SHARES;
constexpr uint32_t CUTS_THIRD = CUTS_COUNT / CUTS_SHARES;
constexpr uint32_t GUARDED_PARTS = 25;
constexpr uint32_t FENCED_PARTS = 76;

uint32_t cuts_list(const cuts_entry_t **cuts);

bool rules_cuts_first(rules_try_t *t);
bool rules_cuts_second(rules_try_t *t);
bool rules_cuts_third(rules_try_t *t);
bool rules_guarded(rules_try_t *t);
bool rules_fenced(rules_try_t *t);

#endif
