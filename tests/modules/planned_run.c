/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/* Says "ran" with the rows that the query of system k walks. */
static int say_rows(const test_api_t *api, uint32_t k)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[k]);
    uint32_t rows = 0;

    for (uint32_t i = 0; i < q->spans; i++)
        rows += test_get_rows(api, test_get_span(api, q, i, 0));
    planned_say(api, "ran", rows, q->spans);
    return (0);
}

TEST(sa)
{
    return (say_rows(api, 0));
}

TEST(sb)
{
    return (say_rows(api, 1));
}

TEST(sc)
{
    return (say_rows(api, 2));
}

TEST(sd)
{
    return (say_rows(api, 3));
}
