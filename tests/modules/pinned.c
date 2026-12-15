/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_module.h"
#include "idle.h"
#include "platform.h"

#ifdef PINNED_RUN
constexpr uint32_t RUN = BRIDGE_RUN_PINNED;
#else
constexpr uint32_t RUN = BRIDGE_RUN_SHARED;
#endif

static void add_one(const test_api_t *api, const char *name,
    const char *phase)
{
    int none = 0;

    (void)api->add_system(api, TEST_STATE(api, bridge_system_statement_t,
        test_put(api, name, 3), 3, test_put(api, phase, 6), 6,
        test_put(api, &none, 0), 0, 0, 0, 0, 0, BRIDGE_IDLE_RUN, RUN));
}

static int say_thread(const test_api_t *api)
{
    bridge_line_t line = { "pin", 3, get_thread_id(), 0 };

    test_log(api, BRIDGE_LOG_INFO, &line);
    return (0);
}

TEST(one)
{
    return (say_thread(api));
}

TEST(two)
{
    return (say_thread(api));
}

TEST(three)
{
    return (say_thread(api));
}

TEST(init)
{
    int none = 0;

    add_one(api, "one", "update");
    add_one(api, "two", "update");
    TEST_ADD_SYSTEM(api, "three", "present", &none, 0, nullptr, 0, nullptr, 0);
    return (0);
}
