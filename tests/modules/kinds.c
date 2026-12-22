/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_module.h"
#include "kinds.h"

#ifdef OTHER
    #define KINDS_NAME(bare) "other:" bare
#else
    #define KINDS_NAME(bare) "kind:" bare
#endif

TEST(init)
{
    TEST_DECLARE(api, BRIDGE_STRUCT, KINDS_NAME("vec2_t"), vec2_t,
        BRIDGE_STRIP, BRIDGE_TABLE);
    TEST_DECLARE(api, BRIDGE_ENUM, KINDS_NAME("team_t"), team_t,
        BRIDGE_STRIP, BRIDGE_TABLE);
    TEST_DECLARE(api, BRIDGE_BITMASK, KINDS_NAME("flags_t"), flags_t,
        BRIDGE_STRIP, BRIDGE_TABLE);
    TEST_COMPONENT(api, KINDS_NAME("body_t"), body_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
#ifdef TURNED
    TEST_DECLARE(api, BRIDGE_STRUCT, KINDS_NAME("apex_t"), vec2_t,
        BRIDGE_STRIP, BRIDGE_TABLE);
    TEST_DECLARE(api, BRIDGE_STRUCT, KINDS_NAME("Mark"), vec2_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
#else
    TEST_DECLARE_TAG(api, KINDS_NAME("Mark"), BRIDGE_DELETE, BRIDGE_TABLE);
#endif
    return (0);
}

TEST(reload)
{
    return (TEST_OWN(init)(api));
}

TEST(shutdown)
{
    return (0);
}
