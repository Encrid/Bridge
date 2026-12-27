/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"
#include "rules_spoiled.h"

static const rules_entry_t RULES[] = {
    { "retyped", rules_retyped },
    { "spoiled", rules_spoiled },
    { "stray", rules_stray },
    { "strayed", rules_strayed },
    { "sought", rules_sought },
    { "filtered", rules_filtered },
    { "aging", rules_aging },
    { "leaves", rules_leaves },
    { "posts", rules_posts },
    { "gaps", rules_gaps },
    { "leads", rules_leads },
    { "given", rules_given },
    { "orphans", rules_orphans },
    { "outgrown", rules_outgrown },
    { "moved", rules_moved },
    { "swaps", rules_swaps },
    { "versions", rules_versions },
    { "crowded", rules_crowded },
    { "halted", rules_halted },
    { "brim", rules_brim },
    { "ranged", rules_ranged },
    { "counted", rules_counted },
    { "returned", rules_returned },
    { "staked", rules_staked },
    { "strips", rules_strips },
    { "shares", rules_shares },
    { "dropped", rules_dropped },
    { "traces", rules_traces },
    { "shape", rules_shape },
    { "swept", rules_swept },
    { "joined", rules_joined },
    { "full", rules_full },
    { "heir", rules_heir },
    { "room", rules_room }
};

uint32_t rules_area_image(const rules_entry_t **rules)
{
    *rules = RULES;
    return (sizeof(RULES) / sizeof(*RULES));
}
