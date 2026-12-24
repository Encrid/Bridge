/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"
#include "reach.h"

static const int ANSWERS[4] = { 0, 3, BRIDGE_END, BRIDGE_AGAIN };

/* Destroys each entity of the first span, and gives the planned answer. */
static int finish(const test_api_t *api, uint32_t k)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[k]);
    const uint32_t *span;
    uint64_t ids[64];
    uint32_t n = 0;

    if (planned.drops[k] && q->spans) {
        span = test_get_span(api, q, 0, 1);
        n = test_get_rows(api, span) % 65u;
        memcpy(ids, api->shared_base + get_blocks(api)[span[0]], 8ull * n);
    }
    for (uint32_t i = 0; i < n; i++)
        api->destroy(api, ids[i]);
    if (planned.turns[0][k].count)
        return (planned_answer(api, 0, k));
    return (ANSWERS[planned.answers[k] % 4]);
}

/* Says "ran" with the rows that the query of system k walks, then ends. */
static int say_rows(const test_api_t *api, uint32_t k)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[k]);
    uint32_t rows = 0;

    for (uint32_t i = 0; i < q->spans; i++)
        rows += test_get_rows(api, test_get_span(api, q, i, 0));
    planned_say(api, "ran", rows, q->spans);
    return (finish(api, k));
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
