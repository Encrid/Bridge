/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>

#include "rules_kept_handover.h"
#include "rules_model.h"

static const rules_entry_t KEPT[] = {
    { "clone", rules_clone },
    { "remains", rules_remains },
    { "guest", rules_guest },
    { "memory", rules_memory },
    { "still", rules_still },
    { "systems", rules_systems },
    { "ranges", rules_ranges },
    { "placed", rules_placed },
    { "emptied", rules_emptied },
    { "tight", rules_tight },
    { "losses", rules_losses },
    { "workers", rules_workers },
    { "usage", rules_usage },
    { "changes", rules_changes },
    { "written", rules_written },
    { "older", rules_older },
    { "doom", rules_doom },
    { "cells", rules_cells },
    { "forged", rules_forged },
    { "heard", rules_heard },
    { "reclone", rules_reclone },
    { "refail", rules_refail },
    { "failing", rules_failing },
    { "world", rules_model }
};

/* Keeps the first fault of a seed. Gives false, as a rule that fails does. */
bool kept_fail(rules_try_t *t, const char *format, ...)
{
    va_list args;

    if (t->why[0])
        return (false);
    va_start(args, format);
    vsnprintf(t->why, sizeof(t->why), format, args);
    va_end(args);
    return (false);
}

uint32_t rules_area_read(const rules_entry_t **rules)
{
    *rules = KEPT;
    return ((uint32_t)(sizeof(KEPT) / sizeof(*KEPT)));
}
