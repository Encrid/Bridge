/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "given.h"

TEST(init)
{
    bridge_term_t none[1] = {};

    given_tell(api, "init");
    TEST_ADD_SYSTEM(api, "after", "update", none, 0, nullptr, 0, nullptr, 0);
    given_tell(api, "added");
    return (0);
}

TEST(after)
{
    const bridge_header_t *h = test_get_header(api);
    char line[64];

    snprintf(line, sizeof(line), "after count %u at %u", h->setting_count,
        h->settings);
    given_say(api, line);
    return (0);
}

TEST(reload)
{
    return (module_init(api));
}

TEST(shutdown)
{
    return (0);
}
