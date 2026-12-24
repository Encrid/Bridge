/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_spoiled.h"

static const rules_entry_t RULES[] = {
    { "retyped", rules_retyped },
    { "spoiled", rules_spoiled },
    { "stray", rules_stray },
    { "full", rules_full },
    { "heir", rules_heir },
    { "room", rules_room }
};

uint32_t rules_area_image(const rules_entry_t **rules)
{
    *rules = RULES;
    return (sizeof(RULES) / sizeof(*RULES));
}
