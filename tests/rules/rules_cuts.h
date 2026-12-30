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
** The parts of guarded, fenced, hedged, railed, walled, moated and gated: 7
** ranges, side by side, of all the parts but these 7 and the shares. A range
** holds whole rules, and none takes more than 1 of 4 of the time of all.
** The table of the cuts goes in shares, and the rule of a share is a case of its
** own: row n is in the share n % CUTS_SHARES. So a new row is in 1 of them, and
** no case is long. The tables claim that no row is left out.
*/
constexpr uint32_t CUTS_COUNT = 409;
constexpr uint32_t CUTS_SHARES = 6;
constexpr uint32_t CUTS_FIRST = (CUTS_COUNT + 5) / CUTS_SHARES;
constexpr uint32_t CUTS_SECOND = (CUTS_COUNT + 4) / CUTS_SHARES;
constexpr uint32_t CUTS_THIRD = (CUTS_COUNT + 3) / CUTS_SHARES;
constexpr uint32_t CUTS_FOURTH = (CUTS_COUNT + 2) / CUTS_SHARES;
constexpr uint32_t CUTS_FIFTH = (CUTS_COUNT + 1) / CUTS_SHARES;
constexpr uint32_t CUTS_SIXTH = CUTS_COUNT / CUTS_SHARES;
constexpr uint32_t RANGES = 7;
constexpr uint32_t GUARDED_PARTS = 2;
constexpr uint32_t FENCED_PARTS = 9;
constexpr uint32_t HEDGED_PARTS = 6;
constexpr uint32_t RAILED_PARTS = 8;
constexpr uint32_t WALLED_PARTS = 30;
constexpr uint32_t MOATED_PARTS = 21;
constexpr uint32_t GATED_PARTS = 17;

uint32_t cuts_list(const cuts_entry_t **cuts);

bool rules_cuts_first(rules_try_t *t);
bool rules_cuts_second(rules_try_t *t);
bool rules_cuts_third(rules_try_t *t);
bool rules_cuts_fourth(rules_try_t *t);
bool rules_cuts_fifth(rules_try_t *t);
bool rules_cuts_sixth(rules_try_t *t);
bool rules_guarded(rules_try_t *t);
bool rules_fenced(rules_try_t *t);
bool rules_hedged(rules_try_t *t);
bool rules_railed(rules_try_t *t);
bool rules_walled(rules_try_t *t);
bool rules_moated(rules_try_t *t);
bool rules_gated(rules_try_t *t);

#endif
