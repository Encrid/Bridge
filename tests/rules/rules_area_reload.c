/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_declare.h"
#include "rules_reload.h"

static const rules_entry_t RULES[] = {
    { "relay", rules_relay },
    { "reload", rules_reload },
    { "relisted", rules_relisted },
    { "declare", rules_declare },
    { "found", rules_found }
};

uint32_t rules_area_reload(const rules_entry_t **rules)
{
    *rules = RULES;
    return (sizeof(RULES) / sizeof(*RULES));
}
