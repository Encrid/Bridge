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
** The parts of guarded, fenced, hedged and walled: 4 ranges, side by side, of
** all the parts but these 4 and the shares. They take about the same time.
** The table of the cuts goes in shares, and the rule of a share is a case of its
** own: row n is in the share n % CUTS_SHARES. So a new row is in 1 of them, and
** no case is long. The tables claim that no row is left out.
*/
constexpr uint32_t CUTS_COUNT = 353;
constexpr uint32_t CUTS_SHARES = 3;
constexpr uint32_t CUTS_FIRST = (CUTS_COUNT + 2) / CUTS_SHARES;
constexpr uint32_t CUTS_SECOND = (CUTS_COUNT + 1) / CUTS_SHARES;
constexpr uint32_t CUTS_THIRD = CUTS_COUNT / CUTS_SHARES;
constexpr uint32_t GUARDED_PARTS = 6;
constexpr uint32_t FENCED_PARTS = 18;
constexpr uint32_t HEDGED_PARTS = 42;
constexpr uint32_t WALLED_PARTS = 35;

uint32_t cuts_list(const cuts_entry_t **cuts);

bool rules_cuts_first(rules_try_t *t);
bool rules_cuts_second(rules_try_t *t);
bool rules_cuts_third(rules_try_t *t);
bool rules_guarded(rules_try_t *t);
bool rules_fenced(rules_try_t *t);
bool rules_hedged(rules_try_t *t);
bool rules_walled(rules_try_t *t);

#endif
