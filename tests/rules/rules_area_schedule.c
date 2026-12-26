/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_answers.h"
#include "rules_kept.h"
#include "rules_levels.h"
#include "rules_schedule.h"
#include "rules_terms.h"

static const rules_entry_t RULES[] = {
    { "match", rules_match },
    { "tell", rules_tell },
    { "chain", rules_chain },
    { "own", rules_own },
    { "order", rules_order },
    { "pairs", rules_pairs },
    { "phase", rules_phase },
    { "gone", rules_gone },
    { "levels", rules_levels },
    { "answers", rules_answers },
    { "terms", rules_terms },
    { "turns", rules_turns },
    { "named", rules_named },
    { "called", rules_called },
    { "late", rules_late },
    { "unfit", rules_unfit },
    { "grown", rules_grown },
    { "barred", rules_barred },
    { "lives", rules_lives }
};

uint32_t rules_area_schedule(const rules_entry_t **rules)
{
    *rules = RULES;
    return (sizeof(RULES) / sizeof(*RULES));
}
