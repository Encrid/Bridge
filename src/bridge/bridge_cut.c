/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"

#ifdef BRIDGE_TEST_BUILD

static const char *const CUT_NAMES[BRIDGE_CUT_IDS] = {
    "none",
    BRIDGE_CUTS(BRIDGE_CUT_TEXT)
};

static uint32_t *cut_state(void)
{
    static uint32_t now;

    return (&now);
}

uint32_t bridge_cut_now(void)
{
    return (*cut_state());
}

int bridge_cut_select(const char *name)
{
    uint32_t i = 0;

    while (i < BRIDGE_CUT_IDS && strcmp(CUT_NAMES[i], name))
        i++;
    if (i == BRIDGE_CUT_IDS)
        return (-1);
    *cut_state() = i;
    return (0);
}

const char *bridge_cut_name(void)
{
    return (CUT_NAMES[*cut_state()]);
}

void bridge_cut_count(uint32_t rounds, uint32_t most, const char *what)
{
    if (rounds <= most)
        return;
    printf("FAIL: %s took more than %u rounds, so it has no end\n", what,
        most);
    (void)fflush(stdout);
    _Exit(1);
}

#else

static_assert(true, "a build that is not a test build has no cut");

#endif
