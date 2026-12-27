/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "bridge_cuts.def"

#ifdef BRIDGE_TEST_BUILD

static const char *const CUT_NAMES[] = { BRIDGE_CUTS(BRIDGE_CUT_TEXT) };

static const char **cut_state(void)
{
    static const char *now = "";

    return (&now);
}

bool bridge_cut_is(const char *name)
{
    return (!strcmp(*cut_state(), name));
}

int bridge_cut_select(const char *name)
{
    constexpr size_t COUNT = sizeof(CUT_NAMES) / sizeof(*CUT_NAMES);
    size_t i = 0;

    while (i < COUNT && strcmp(CUT_NAMES[i], name))
        i++;
    if (i == COUNT && strcmp(name, "none"))
        return (-1);
    *cut_state() = i < COUNT ? CUT_NAMES[i] : "";
    return (0);
}

const char *bridge_cut_name(void)
{
    const char *name = *cut_state();

    return (*name ? name : "none");
}

#else

static_assert(true, "a build that is not a test build has no cut");

#endif
