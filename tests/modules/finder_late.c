/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "finder.h"

#ifdef FIND_TWICE
static const char LATE[] = "shown:Lit";
#else
static const char LATE[] = "game:Position";
#endif

uint32_t test_find_name(const char *name, uint32_t len)
{
    return (bridge_find(BRIDGE_STATE(bridge_lookup_t,
        bridge_put(name, len), len, 0, 0, 0)));
}

void test_say_late(void)
{
    uint32_t slot = test_find_name(LATE, sizeof(LATE) - 1);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "late", slot, BRIDGE_HEADER(types));
}

BRIDGE_EXPORT(twin) int twin(void)
{
    test_say_late();
    return (0);
}

void test_add_twin(void)
{
    BRIDGE_ADD_SYSTEM("twin", "present", nullptr, 0, nullptr, 0, nullptr,
        0);
}
