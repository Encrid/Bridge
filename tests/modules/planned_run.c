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

/* The types of the plan that have a column in a table, as bits. */
static uint32_t get_held(const test_api_t *api, uint32_t table)
{
    const uint32_t *bases = get_column_bases(api);
    const uint32_t types = test_get_header(api)->types;
    uint32_t held = 0;

    for (uint32_t k = 0; k < 4; k++)
        held |= (uint32_t)(bases[table * types + planned.types[k]] != 0)
            << k;
    return (held);
}

/* Says "ran" with the ids that a query with a target term lists. */
static const bridge_query_t *say_ids(const test_api_t *api,
    const bridge_query_t *q)
{
    uint32_t sum = 0;
    uint64_t id;

    for (uint32_t i = 0; i < q->spans; i++) {
        memcpy(&id, api->private_base + q->at + 8ull * i, sizeof(id));
        sum += (uint32_t)id;
    }
    planned_say(api, "ran", q->spans, sum);
    return (q);
}

/* Says "ran" with the rows and the tables that the query of system k walks. */
static const bridge_query_t *say_query(const test_api_t *api, uint32_t k)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[k]);
    uint32_t rows = 0;

    if (planned.lists[k])
        return (say_ids(api, q));
    for (uint32_t i = 0; i < q->spans; i++)
        rows += test_get_rows(api, test_get_span(api, q, i, 0));
    planned_say(api, "ran", rows, q->spans);
    if (planned.leads && q->spans)
        planned_say(api, "led", get_held(api, test_get_span(api, q, 0,
            0)[0]), 0);
    return (q);
}

/* A system that adds a type gives it to its first entity, and says it. */
static int say_rows(const test_api_t *api, uint32_t k)
{
    const bridge_query_t *q = say_query(api, k);
    uint64_t id;

    if (planned.adds[k] && q->spans) {
        memcpy(&id, api->shared_base + get_blocks(api)[test_get_span(api, q,
            0, 1)[0]], sizeof(id));
        api->attach(api, id, planned.types[planned.adds[k] - 1],
            planned_put_value(api, planned.adds[k] - 1, 1));
        planned_say(api, "gave", (uint32_t)(id >> 32), (uint32_t)id);
        (void)say_query(api, k);
    }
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
