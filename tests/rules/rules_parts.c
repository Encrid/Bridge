/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_run.h"

/* The parts of each rule lie side by side, with their fixed seeds. */
static const rules_part_t PARTS[] = {
    { "refused", "refused", 4 },
    { "refused", "entered", 34, true },
    { "memory", "swept", 84 },
    { "memory", "memory", 2 },
    { "memory", "still", 22 },
    { "stated", "deployed", 239 },
    { "stated", "backed", 67 },
    { "stated", "ranges", 4 },
    { "stated", "posed", 16 },
    { "stated", "budget", 1 },
    { "stated", "reach", 1 },
    { "descriptor", "declare", 3 },
    { "descriptor", "worded", 16 },
    { "statements", "abi-fault", 13 },
    { "statements", "word", 25 },
    { "statements", "named", 70 },
    { "statements", "stated", 6 },
    { "statements", "terms", 300 },
    { "statements", "found", 3 },
    { "retype", "reload", 3 },
    { "retype", "relay", 8 },
    { "retype", "moved", 8 },
    { "retype", "swaps", 8 },
    { "retype", "relisted", 300 },
    { "world", "world", 8 },
    { "world", "called", 204 },
    { "world", "late", 8 },
    { "world", "stray", 8 },
    { "world", "doom", 8 },
    { "world", "clone", 6 },
    { "world", "tell", 3 },
    { "world", "match", 12 },
    { "world", "alloc", 4 },
    { "world", "room", 4 },
    { "world", "full", 4 },
    { "world", "columns", 2 },
    { "world", "grown", 4 },
    { "world", "cells", 12 },
    { "world", "changes", 4 },
    { "world", "placed", 8 },
    { "world", "emptied", 12 },
    { "world", "tight", 4 },
    { "world", "filtered", 16 },
    { "world", "aging", 4 },
    { "world", "leaves", 4 },
    { "world", "posts", 8 },
    { "world", "leads", 64 },
    { "world", "gaps", 16 },
    { "world", "given", 32 },
    { "world", "orphans", 4 },
    { "world", "outgrown", 4 },
    { "world", "written", 4 },
    { "world", "heard", 8 },
    { "world", "heir", 4 },
    { "world", "counted", 8 },
    { "world", "staked", 8 },
    { "world", "strips", 4 },
    { "world", "unload-held", 2 },
    { "world", "unload-policy", 4 },
    { "modules", "load", 2 },
    { "modules", "lives", 197 },
    { "modules", "destroy", 2 },
    { "modules", "revive", 2 },
    { "modules", "refail", 16 },
    { "modules", "reclone", 8 },
    { "modules", "churn", 3 },
    { "modules", "share", 2 },
    { "modules", "ranged", 8 },
    { "modules", "workers", 4 },
    { "modules", "usage", 4 },
    { "modules", "listed", 210 },
    { "order", "levels", 38 },
    { "order", "order", 3 },
    { "order", "own", 3 },
    { "order", "pairs", 3 },
    { "phase", "answers", 57 },
    { "phase", "phase", 3 },
    { "phase", "turns", 9 },
    { "phase", "slices", 4 },
    { "phase", "barred", 4 },
    { "phase", "fail", 2 },
    { "phase", "gone", 2 },
    { "phase", "chain", 3 },
    { "phase", "log", 4 },
    { "phase", "ring", 2 },
    { "phase", "mapped", 446 },
    { "settings", "settings", 4 },
    { "settings", "filled", 142 },
    { "peers", "delta", 8 },
    { "peers", "size", 4 },
    { "peers", "determinism", 8 },
    { "peers", "joined", 17 },
    { "peers", "failing", 8 },
    { "peers", "retyped", 4 },
    { "peers", "guest", 16 },
    { "peers", "remains", 16 },
    { "peers", "halted", 8 },
    { "peers", "brim", 8 },
    { "peers", "returned", 8 },
    { "peers", "shares", 8 },
    { "peers", "dropped", 8 },
    { "peers", "traces", 8 },
    { "peers", "sought", 8 },
    { "spoiled", "spoiled", 4 },
    { "spoiled", "forged", 8 },
    { "spoiled", "crowded", 4 },
    { "spoiled", "older", 4 },
    { "spoiled", "systems", 4 },
    { "spoiled", "shape", 44, true },
    { "world", "strayed", 8 },
    { "cuts", "cuts", 244 },
    { "guarded", "guarded", 25 },
    { "fenced", "fenced", 81 }
};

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
