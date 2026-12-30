/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"
#include "reach.h"

/* Whether each row of the first type has the index of its entity as its value. */
static bool sees_values(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    uint32_t base;
    uint32_t value;
    uint32_t id;
    bool ok = true;

    for (uint32_t t = 1; t < h->tables; t++) {
        base = get_column_bases(api)[t * h->types + planned.types[0]];
        for (uint32_t i = 0; ok && base && i < test_get_rows(api, &t); i++) {
            memcpy(&value, api->shared_base + base + 4ull * i, sizeof(value));
            memcpy(&id, api->shared_base + get_blocks(api)[t] + 8ull * i,
                sizeof(id));
            ok = value == id;
        }
    }
    return (ok);
}

static uint32_t count_tables(const test_api_t *api, uint32_t slot)
{
    const bridge_header_t *h = test_get_header(api);
    uint32_t n = 0;

    for (uint32_t t = 1; t < h->tables; t++)
        n += get_column_bases(api)[t * h->types + slot] != 0;
    return (n);
}

/* The rows whose reference names an entity that has the first type. */
static uint32_t count_aims(const test_api_t *api, uint32_t slot)
{
    const bridge_header_t *h = test_get_header(api);
    const uint32_t *bases = get_column_bases(api);
    bridge_entity_t e;
    uint32_t n = 0;
    uint64_t to;

    for (uint32_t t = 1; t < h->tables; t++)
        for (uint32_t i = 0; bases[t * h->types + slot]
            && i < test_get_rows(api, &t); i++) {
            memcpy(&to, api->shared_base + bases[t * h->types + slot]
                + 8ull * i, sizeof(to));
            e = get_entity_index(api)[(uint32_t)to];
            n += to && e.generation == to >> 32 && e.table
                && bases[e.table * h->types + planned.types[0]];
        }
    return (n);
}

/* Where the spans begin: docs/extern/bridge_abi.h.md, *The span region*. */
static uint32_t get_start(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);

    return ((h->owned + 4 + 8 * BRIDGE_OWNED_CAP + h->types
        * planned.system_count + 7) & ~7u);
}

/*
** Whether each query of a plan of n 4 shows all that it matches, in the spans of
** the module. If one is empty, each query is empty only if its bytes have no
** room after those before it: the tables of each query, then the ids of each
** query with a target term. Notes the most bytes that all of them need.
*/
bool planned_see_lists(const test_api_t *api)
{
    const uint32_t end = test_get_header(api)->queries + planned.grows[1];
    uint32_t count[2][PLANNED_MOST] = {};
    uint32_t at = get_start(api);
    uint32_t need = 0;
    bool short_of = false;
    bool ok = true;

    for (uint32_t n = 0; n < 2 * planned.system_count; n++) {
        const uint32_t k = n % planned.system_count;
        const uint32_t size = n < planned.system_count ? 4 : 8;
        const uint32_t slot = planned.asked[k][0].slot;
        const bridge_query_t *q = test_get_query(api, planned.systems[k]);
        const bool shows = planned.lists[k] == (size == 8);

        count[size == 8][k] = size == 4 ? count_tables(api, slot) : shows
            ? count_aims(api, slot) : 0;
        need = size == 8 && !k ? (need + 7) & ~7u : need;
        need += size * count[size == 8][k];
        short_of |= shows && !q->spans && count[size == 8][k];
        ok = ok && (!shows || !q->spans || (q->spans == count[size == 8][k]
            && q->at + size * q->spans <= end));
    }
    planned.grown[0] = need > planned.grown[0] ? need : planned.grown[0];
    planned.grown[1] += short_of;
    for (uint32_t n = 0; short_of && n < 2 * planned.system_count; n++) {
        const uint32_t k = n % planned.system_count;
        const uint32_t size = n < planned.system_count ? 4 : 8;
        const uint32_t bytes = size * count[size == 8][k];
        const bool shows = planned.lists[k] == (size == 8);

        at = size == 8 && !k ? (at + 7) & ~7u : at;
        ok = ok && (!shows || !bytes || (at + bytes <= end)
            == (test_get_query(api, planned.systems[k])->spans != 0));
        at += at + bytes <= end ? bytes : 0;
    }
    return (ok);
}

static bool sees_all(const test_api_t *api)
{
    return (planned_see_whole(api) && sees_values(api)
        && planned_see_lists(api));
}

/* Ends entity i, or takes its first type, so that a table can go. */
static bool end_one(const test_api_t *api, uint32_t i, uint64_t id)
{
    if (i % 3 == 2)
        api->destroy(api, id);
    else if (i % 5 == 4)
        api->detach(api, id, planned.types[0]);
    return (sees_all(api));
}

/*
** Makes the entities of n 4, 1 time. Entity i has the first type of the plan, and
** the others by the bits of i that turn those of the plan. Some name the entity
** before them, and some go again. So a change can make a table, or end one.
** After each change, the view is whole. Says "grown" with the most bytes that the
** queries needed, and how many views had a query with no room.
*/
void planned_grow(const test_api_t *api, uint32_t k)
{
    const uint32_t bits = planned.grows[2];
    uint32_t value;
    uint32_t last = BRIDGE_ZEROED;
    uint64_t id;
    bool ok = true;

    for (uint32_t i = 0; ok && i < planned.grows[0]; i++) {
        id = api->spawn(api);
        value = test_put(api, &id, sizeof(id));
        for (uint32_t j = 0; ok && j < planned.type_count; j++) {
            if (planned.refs[j] ? i % 4 != 1 : j && !((i ^ bits) >> (j - 1)
                & 1))
                continue;
            api->attach(api, id, planned.types[j], planned.refs[j] ? last
                : value);
            ok = sees_all(api);
        }
        ok = ok && end_one(api, i, id);
        last = value;
    }
    if (!ok)
        planned_say(api, "strange memory", k, 7);
    planned.grows[0] = 0;
    planned_say(api, "grown", planned.grown[0], planned.grown[1]);
    planned_say(api, "begins", test_get_header(api)->queries, 0);
}
