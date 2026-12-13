/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "offsets_idle.h"
#include "finder.h"

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}

BRIDGE_EXPORT(reload) int reload(void)
{
    test_say_late();
    return (0);
}

BRIDGE_EXPORT(heard) int heard(void)
{
    test_say_late();
    return (0);
}

void test_add_heard(uint32_t pos)
{
    bridge_term_t one[1] = {{ pos, BRIDGE_READ, BRIDGE_AND, 0 }};

    (void)BRIDGE_OBSERVER("heard", BRIDGE_ON_ENTER, one, 1, nullptr, 0,
        nullptr, 0);
}
