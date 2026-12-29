/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_cuts.h"
#include "rules_run.h"

/* The parts of each rule lie side by side, with their fixed seeds. */
static const rules_part_t PARTS[] = {
    { "refused", "refused", 2, .reloads = RULES_RELOADS },
    { "refused", "entered", 34, true },
    { "turned", "turned", 3, .heap = 2,
        .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "memory", "swept", 84, .reloads = RULES_OLDER },
    { "memory", "memory", 2, .reloads = RULES_RELOADS },
    { "stated", "deployed", 239 },
    { "stated", "backed", 67, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "stated", "ranges", 4, .idle = true },
    { "stated", "posed", 16, .reloads = RULES_RELOADS },
    { "stated", "budget", 1, .idle = true },
    { "stated", "unfit", 12 },
    { "descriptor", "declare", 4, .idle = true },
    { "descriptor", "worded", 16, .idle = true },
    { "statements", "abi-fault", 13 },
    { "statements", "word", 8, .heap = 7 },
    { "statements", "named", 70, .idle = true },
    { "statements", "stated", 6, .idle = true,
        .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "statements", "terms", 32, true },
    { "statements", "found", 3, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "retype", "reload", 3, .idle = true,
        .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "retype", "relay", 8, .idle = true },
    { "retype", "moved", 8, .reloads = RULES_RELOADS | RULES_ORPHANS
        | RULES_OLDER | RULES_LONE },
    { "retype", "versions", 16, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "retype", "relisted", 300, .idle = true,
        .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "swaps", "swaps", 8, .reloads = RULES_RELOADS | RULES_ORPHANS
        | RULES_OLDER | RULES_LONE },
    { "world", "world", 5 },
    { "world", "called", 204 },
    { "world", "late", 8,
        .reloads = RULES_RELOADS | RULES_ORPHANS | RULES_OLDER },
    { "world", "stray", 8 },
    { "world", "clone", 6 },
    { "world", "alloc", 4, .reloads = RULES_RELOADS },
    { "world", "cells", 12, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "world", "gaps", 16, true },
    { "world", "strayed", 8, true },
    { "filtered", "match", 12 },
    { "filtered", "changes", 4, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "filtered", "filtered", 16,
        .reloads = RULES_RELOADS | RULES_ORPHANS | RULES_OLDER },
    { "filtered", "aging", 4, true },
    { "filtered", "leads", 64,
        .reloads = RULES_RELOADS | RULES_ORPHANS | RULES_OLDER },
    { "filtered", "written", 4 },
    { "filtered", "counted", 8, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "room", "room", 4 },
    { "room", "full", 4 },
    { "room", "grown", 4, .idle = true },
    { "room", "placed", 8, .reloads = RULES_RELOADS | RULES_OLDER },
    { "room", "emptied", 12 },
    { "room", "tight", 4 },
    { "room", "outgrown", 4 },
    { "room", "staked", 8 },
    { "unload", "leaves", 4 },
    { "unload", "posts", 8 },
    { "unload", "given", 32, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "unload", "orphans", 4, .idle = true },
    { "unload", "heir", 12 },
    { "unload", "strips", 4 },
    { "unload", "unload-held", 2 },
    { "unload", "unload-policy", 4 },
    { "doom", "doom", 8, .idle = true,
        .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "modules", "load", 2 },
    { "modules", "lives", 197, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "modules", "refail", 16, .reloads = RULES_RELOADS },
    { "modules", "reclone", 8, .reloads = RULES_RELOADS },
    { "modules", "churn", 3 },
    { "modules", "share", 2, .reloads = RULES_RELOADS },
    { "modules", "ranged", 8, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "modules", "workers", 8,
        .reloads = RULES_RELOADS | RULES_ORPHANS | RULES_OLDER },
    { "modules", "usage", 4, .idle = true, .reloads = RULES_RELOADS },
    { "modules", "listed", 210, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "phase", "levels", 38,
        .reloads = RULES_RELOADS | RULES_ORPHANS | RULES_OLDER },
    { "phase", "answers", 57 },
    { "phase", "turns", 9 },
    { "phase", "slices", 4 },
    { "phase", "barred", 4 },
    { "phase", "gone", 2 },
    { "phase", "chain", 3, .idle = true },
    { "phase", "log", 4 },
    { "phase", "ring", 2 },
    { "phase", "mapped", 446, .reloads = RULES_RELOADS | RULES_OLDER },
    { "settings", "settings", 4, .idle = true },
    { "settings", "filled", 142,
        .reloads = RULES_RELOADS | RULES_ORPHANS | RULES_LONE },
    { "peers", "delta", 8 },
    { "peers", "size", 4 },
    { "peers", "determinism", 8 },
    { "peers", "joined", 17, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "peers", "failing", 8,
        .reloads = RULES_RELOADS | RULES_ORPHANS | RULES_OLDER },
    { "peers", "retyped", 4, .heap = 4 },
    { "peers", "guest", 16 },
    { "peers", "remains", 16 },
    { "peers", "halted", 8, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "peers", "brim", 8, .idle = true,
        .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "peers", "returned", 8, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "peers", "shares", 8, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "peers", "dropped", 8, .idle = true,
        .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "peers", "traces", 8 },
    { "peers", "sought", 8,
        .reloads = RULES_RELOADS | RULES_ORPHANS | RULES_OLDER },
    { "spoiled", "spoiled", 2, true, .reloads = RULES_RELOADS },
    { "spoiled", "forged", 8 },
    { "spoiled", "crowded", 4 },
    { "spoiled", "older", 4, .idle = true },
    { "spoiled", "systems", 4 },
    { "spoiled", "shape", 46, true, .reloads = RULES_RELOADS | RULES_ORPHANS },
    { "cuts-first", "cuts-first", CUTS_FIRST, .idle = true },
    { "cuts-second", "cuts-second", CUTS_SECOND, .idle = true },
    { "cuts-third", "cuts-third", CUTS_THIRD, .idle = true },
    { "cuts-fourth", "cuts-fourth", CUTS_FOURTH, .idle = true },
    { "cuts-fifth", "cuts-fifth", CUTS_FIFTH, .idle = true },
    { "cuts-sixth", "cuts-sixth", CUTS_SIXTH, .idle = true },
    { "guarded", "guarded", GUARDED_PARTS, .idle = true },
    { "fenced", "fenced", FENCED_PARTS, .idle = true },
    { "hedged", "hedged", HEDGED_PARTS, .idle = true },
    { "walled", "walled", WALLED_PARTS, .idle = true },
    { "moated", "moated", MOATED_PARTS, .idle = true },
    { "gated", "gated", GATED_PARTS, .idle = true }
};

static_assert(sizeof(PARTS) / sizeof(*PARTS) == GUARDED_PARTS + FENCED_PARTS
    + HEDGED_PARTS + WALLED_PARTS + MOATED_PARTS + GATED_PARTS + CUTS_SHARES
    + RANGES);

uint32_t rules_list_parts(const rules_part_t **parts)
{
    *parts = PARTS;
    return (sizeof(PARTS) / sizeof(*PARTS));
}

const rules_part_t *rules_find_part(const char *name)
{
    for (size_t i = 0; i < sizeof(PARTS) / sizeof(*PARTS); i++)
        if (!strcmp(PARTS[i].part, name))
            return (&PARTS[i]);
    return (nullptr);
}
