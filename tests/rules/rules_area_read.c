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
    { "systems", rules_systems },
    { "ranges", rules_ranges },
    { "placed", rules_placed },
    { "emptied", rules_emptied },
    { "tight", rules_tight },
    { "workers", rules_workers },
    { "usage", rules_usage },
    { "changes", rules_changes },
    { "written", rules_written },
    { "older", rules_older },
    { "doom", rules_doom },
    { "cells", rules_cells },
    { "forged", rules_forged },
    { "reclone", rules_reclone },
    { "refail", rules_refail },
    { "failing", rules_failing },
    { "turned", rules_turned },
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

/* Tells how many times a seed reached each of n kinds. True if it did each. */
bool rules_reached(const rules_try_t *t, const char *part,
    const char *const *names, const uint32_t *reached, uint32_t n)
{
    bool all = true;

    printf("%s: seed %llu: reached", part, (unsigned long long)t->seed);
    for (uint32_t k = 0; k < n; k++) {
        printf(" %s %u", names[k], reached[k]);
        all = all && reached[k];
    }
    printf("\n");
    return (all);
}

uint32_t rules_area_read(const rules_entry_t **rules)
{
    *rules = KEPT;
    return ((uint32_t)(sizeof(KEPT) / sizeof(*KEPT)));
}
