/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"
#include "reach.h"

/* The entities that 1 way to read gives, in no order. */
typedef struct {
    uint32_t count;
    uint32_t sum;
} way_t;

/* Whether an entity of a table has a type, by the cells of the header. */
static bool has_type(const test_api_t *api, uint32_t slot, uint32_t table,
    uint32_t index)
{
    const uint32_t kind = get_kind(api, slot);

    if (kind == BRIDGE_SPARSE_SET)
        return (test_get_sparse_index(api, slot)[index]);
    return ((kind != BRIDGE_TABLE && kind != BRIDGE_TOGGLE) || (table
        && get_column_bases(api)[table * test_get_header(api)->types
            + slot]));
}

/* Whether the terms of system k take an entity of a table. */
static bool takes(const test_api_t *api, uint32_t k, uint32_t table,
    uint32_t index)
{
    const bridge_term_t *t = planned.asked[k];
    bool owed = false;
    bool has;

    for (uint32_t i = 0; i < planned.asked_count[k]; i++) {
        has = has_type(api, t[i].slot, table, index);
        if (t[i].oper != BRIDGE_OR && owed)
            return (false);
        if (t[i].oper == BRIDGE_OR)
            owed = (!i || t[i - 1].oper != BRIDGE_OR || owed) && !has;
        else if (t[i].oper != BRIDGE_OPTIONAL
            && has == (t[i].oper == BRIDGE_NOT))
            return (false);
    }
    return (!owed);
}

/* The slot of the set that system k walks, or none if it walks tables. */
static uint32_t find_set(const test_api_t *api, uint32_t k)
{
    const bridge_term_t *t = planned.asked[k];
    uint32_t set = PLANNED_NONE;

    for (uint32_t i = 0; i < planned.asked_count[k]; i++) {
        if (t[i].oper == BRIDGE_NOT || t[i].oper == BRIDGE_OPTIONAL)
            continue;
        if (get_kind(api, t[i].slot) != BRIDGE_SPARSE_SET)
            return (PLANNED_NONE);
        set = set == PLANNED_NONE ? t[i].slot : set;
    }
    return (set);
}

/*
** Adds the entities of the rows of a table that the terms take. A walk of
** tables reads an entity in the table that the index names for it.
*/
static void add_rows(const test_api_t *api, uint32_t k, uint32_t table,
    way_t *way)
{
    const uint8_t *ids = api->shared_base + get_blocks(api)[table];
    const bool set = find_set(api, k) != PLANNED_NONE;
    uint32_t in;
    uint64_t id;

    for (uint32_t r = 0; r < test_get_rows(api, &table); r++) {
        memcpy(&id, ids + 8ull * r, sizeof(id));
        in = get_entity_index(api)[(uint32_t)id].table;
        if ((!set && in != table)
            || !takes(api, k, set ? in : table, (uint32_t)id))
            continue;
        way->count++;
        way->sum += (uint32_t)(id >> 32 ^ id << 8) * 0x9e3779b1u;
    }
}

static way_t read_query(const test_api_t *api, uint32_t k)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[k]);
    way_t way = {};

    for (uint32_t i = 0; i < q->spans; i++)
        add_rows(api, k, test_get_span(api, q, i, 0)[0], &way);
    return (way);
}

static way_t read_columns(const test_api_t *api, uint32_t k)
{
    const bridge_header_t *h = test_get_header(api);
    const uint32_t set = find_set(api, k);
    way_t way = {};

    for (uint32_t t = 1; t < h->tables; t++)
        if (set == PLANNED_NONE || get_column_bases(api)[t * h->types + set])
            add_rows(api, k, t, &way);
    return (way);
}

static way_t read_index(const test_api_t *api, uint32_t k)
{
    const bridge_entity_t *e = get_entity_index(api);
    const bool set = find_set(api, k) != PLANNED_NONE;
    way_t way = {};
    uint64_t id;

    for (uint32_t i = 1; i < test_get_header(api)->entities; i++) {
        if (!e[i].generation || e[i].generation == UINT32_MAX
            || (!set && !e[i].table) || !takes(api, k, e[i].table, i))
            continue;
        id = (uint64_t)e[i].generation << 32 | i;
        way.count++;
        way.sum += (uint32_t)(id >> 32 ^ id << 8) * 0x9e3779b1u;
    }
    return (way);
}

/*
** Whether the slot of system k is in the region of the slots, and its query,
** the columns and the index give the same entities. A target term follows a
** reference, which no cell tells. A query that gives none of them says "unseen":
** only the host knows if Bridge stopped the module for its spans. A plan of
** n 4 knows it too: planned_see_lists.
*/
bool planned_see_ways(const test_api_t *api, uint32_t k)
{
    const bridge_header_t *h = test_get_header(api);
    way_t way[3];

    if (!planned.asked_count[k] || planned.lists[k])
        return (true);
    if (h->queries + sizeof(bridge_query_t) * (planned.systems[k] + 1ull)
        > h->observers)
        return (false);
    way[0] = read_query(api, k);
    way[1] = read_columns(api, k);
    way[2] = read_index(api, k);
    if (!way[0].count && way[1].count && !planned.grows[0])
        planned_say(api, "unseen", k, way[1].count);
    return ((!way[0].count || (way[0].count == way[1].count
        && way[0].sum == way[1].sum)) && way[1].count == way[2].count
        && way[1].sum == way[2].sum);
}
