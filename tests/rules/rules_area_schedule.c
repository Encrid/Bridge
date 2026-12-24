/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_schedule.h"

static const rules_entry_t RULES[] = {
    { "match", rules_match },
    { "tell", rules_tell },
    { "chain", rules_chain },
    { "own", rules_own },
    { "order", rules_order },
    { "pairs", rules_pairs },
    { "phase", rules_phase },
    { "called", rules_called }
};

uint32_t rules_area_schedule(const rules_entry_t **rules)
{
    *rules = RULES;
    return (sizeof(RULES) / sizeof(*RULES));
}
