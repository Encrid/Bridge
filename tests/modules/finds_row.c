/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_module.h"

/* Holds a type of the module t by find. A host writes the type in its name. */
TEST(init)
{
    static const char NAME[] = "t:Row";
    uint32_t len = (uint32_t)strlen(NAME);

    return (api->find(api, TEST_STATE(api, bridge_lookup_t,
        test_put(api, NAME, len), len, 0, 0, 0)) == BRIDGE_NO_SLOT);
}

TEST(shutdown)
{
    return (0);
}
