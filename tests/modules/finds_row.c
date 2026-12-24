/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_module.h"

/*
** Holds types of 2 other modules by find. A host writes them in its name.
** A field of the second type names the third one, so the third one leaves
** the module first, while the second one still names it.
*/
TEST(init)
{
    static const char *const NAMES[] = { "t:Row", "kind:body_t",
        "kind:vec2_t" };
    uint32_t lost = 0;
    uint32_t len;

    for (uint32_t i = 0; i < 3; i++) {
        len = (uint32_t)strlen(NAMES[i]);
        lost += api->find(api, TEST_STATE(api, bridge_lookup_t,
            test_put(api, NAMES[i], len), len, 0, 0, 0)) == BRIDGE_NO_SLOT;
    }
    return ((int)lost);
}

TEST(reload)
{
    return (0);
}

TEST(shutdown)
{
    return (0);
}
