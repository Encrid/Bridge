/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_claim.h"
#include "bridge_cut.h"

#ifdef BRIDGE_TEST_BUILD

    #include <stdlib.h>

static void pass(void)
{
}

static void (*const ENDS[2])(void) = { abort, pass };

void bridge_claim(bool holds)
{
    const bool turned = BRIDGE_CUT(claim_turned);

    ENDS[(holds ^ turned) | !(bridge_cut_is("") | turned)]();
}

#else

static_assert(true, "a build that is not a test build has no claim");

#endif
