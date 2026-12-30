/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"
#include "reach.h"

static uint64_t fold(uint64_t h, const void *bytes, uint64_t len)
{
    const uint8_t *at = bytes;

    for (uint64_t i = 0; i < len; i++)
        h = (h ^ at[i]) * 0x100000001b3ull;
    return (h);
}

/* The value of a type of the plan in each row of a table, or its bit. */
static uint64_t fold_column(const test_api_t *api, uint64_t h, uint32_t k,
    uint32_t table)
{
    const uint32_t base = get_column_bases(api)[table
        * test_get_header(api)->types + planned.types[k]];
    const uint32_t rows = test_get_rows(api, &table);
    uint32_t at;
    uint8_t on;

    h = fold(h, &base, sizeof(base));
    if (base <= BRIDGE_EMPTY_COLUMN)
        return (h);
    h = fold(h, api->shared_base + base, (uint64_t)rows * planned.sizes[k]);
    if (planned.kinds[k] != BRIDGE_TOGGLE)
        return (h);
    memcpy(&at, api->shared_base + base - 16, sizeof(at));
    for (uint32_t i = 0; i < rows; i++) {
        on = api->shared_base[at + i / 8] >> i % 8 & 1;
        h = fold(h, &on, 1);
    }
    return (h);
}

/* The place in each sparse set of the plan of each row of a table. */
static uint64_t fold_places(const test_api_t *api, uint64_t h, uint32_t k,
    uint32_t table)
{
    const uint8_t *ids = api->shared_base + get_blocks(api)[table];
    const uint32_t *index;
    uint64_t id;
    uint32_t at;

    if (!planned.sparse[k])
        return (h);
    index = test_get_sparse_index(api, planned.types[k]);
    for (uint32_t i = 0; i < test_get_rows(api, &table); i++) {
        memcpy(&id, ids + 8ull * i, sizeof(id));
        at = index[(uint32_t)id];
        h = fold(h, &at, sizeof(at));
        if (at > BRIDGE_EMPTY_COLUMN)
            h = fold(h, api->shared_base + at, planned.sizes[k]);
    }
    return (h);
}

/*
** Says "seen" with a digest of what the query of system k gives, in its order:
** the ids of a target term, or each table with its rows, its ids and its values.
*/
void planned_say_seen(const test_api_t *api, uint32_t k)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[k]);
    uint64_t h = 0xcbf29ce484222325ull;
    uint32_t table;
    uint32_t rows;

    if (planned.lists[k])
        h = fold(h, api->private_base + q->at, 8ull * q->spans);
    for (uint32_t i = 0; !planned.lists[k] && i < q->spans; i++) {
        table = test_get_span(api, q, i, 0)[0];
        rows = test_get_rows(api, &table);
        h = fold(h, &table, sizeof(table));
        h = fold(h, &rows, sizeof(rows));
        h = fold(h, api->shared_base + get_blocks(api)[table], 8ull * rows);
        for (uint32_t n = 0; n < planned.type_count && n < PLANNED_MOST; n++)
            h = fold_places(api, fold_column(api, h, n, table), n, table);
    }
    planned_say(api, "seen", (uint32_t)h, (uint32_t)(h >> 32));
}

/*
** Says "worth" with how many rows have a column of the first type of the plan,
** and the sum of the first 4 bytes of its value in them.
*/
void planned_say_worth(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    uint32_t count = 0;
    uint32_t sum = 0;
    uint32_t base;
    uint32_t value;

    for (uint32_t t = 1; t < h->tables; t++) {
        base = get_column_bases(api)[t * h->types + planned.types[0]];
        for (uint32_t i = 0; base && i < test_get_rows(api, &t); i++) {
            memcpy(&value, api->shared_base + base + (uint64_t)i
                * planned.sizes[0], sizeof(value));
            sum += value;
            count++;
        }
    }
    planned_say(api, "worth", count, sum);
}
