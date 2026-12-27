/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"

/*
** Fills the ids of the types up to the end of the first word of a set of
** types, so the types of the next modules lie in 2 words: plan_open.
*/
constexpr uint32_t FILLS = 62;

static int declare(void)
{
    char name[] = "zz:F00";

    for (uint32_t i = 0; i < FILLS; i++) {
        name[4] = (char)('0' + i / 10);
        name[5] = (char)('0' + i % 10);
        (void)BRIDGE_DECLARE_TAG(name, BRIDGE_STRIP, BRIDGE_TABLE);
    }
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    return (declare());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (declare());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
