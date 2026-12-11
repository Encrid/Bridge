/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "toggle.h"

TEST(lone_a)
{
    a_t value = { 99 };

    TEST_ATTACH(api, api->spawn(api), ntoggle_a, value);
    return (0);
}

TEST(dim)
{
    return (0);
}

void ntoggle_add_lone(const test_api_t *api)
{
    bridge_term_t maybe[2] = {{ ntoggle_a, BRIDGE_READ, BRIDGE_AND, 0 },
        { ntoggle_t, BRIDGE_WRITE, BRIDGE_OPTIONAL, 0 }};

    TEST_ADD_SYSTEM(api, "lone_a", "far", maybe, 0, &ntoggle_a, 1,
        nullptr, 0);
    TEST_ADD_SYSTEM(api, "dim", "near", maybe, 2, nullptr, 0, nullptr, 0);
}
