/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"
#include "reach.h"

/* What the terms of system k say of a slot: docs/extern, *Access*. */
static uint32_t get_stated(uint32_t k, uint32_t slot)
{
    const bridge_term_t *t = planned.asked[k];
    uint32_t most = 0;

    for (uint32_t i = 0; i < planned.asked_count[k]; i++)
        if (t[i].slot == slot && t[i].oper != BRIDGE_NOT
            && t[i].oper != BRIDGE_TARGET_NOT && t[i].access > most)
            most = t[i].access;
    return (most);
}

/* Whether the place that an entry of the index names has its entity. */
static bool sees_entity(const test_api_t *api, const bridge_entity_t *e,
    uint32_t index)
{
    uint64_t id;

    if (!e->table)
        return (!e->row);
    if (e->table >= test_get_header(api)->tables
        || e->row >= test_get_rows(api, &e->table))
        return (false);
    memcpy(&id, api->shared_base + get_blocks(api)[e->table] + 8ull * e->row,
        sizeof(id));
    return (id == ((uint64_t)e->generation << 32 | index));
}

/*
** Whether each entry of the index names the place of its entity, and the
** bytes that an empty column reads are 0.
*/
static bool sees_index(const test_api_t *api)
{
    static const uint64_t zero;
    const bridge_header_t *h = test_get_header(api);
    const bridge_entity_t *e = (const void *)(api->shared_base
        + h->entity_index);

    for (uint32_t i = 0; i < h->entities; i++)
        if (!sees_entity(api, e + i, i))
            return (false);
    return (!memcmp(api->shared_base, &zero, sizeof(zero)));
}

/* Whether the index of a sparse set gives the place of a row of its table. */
static bool sees_row(const test_api_t *api, uint32_t k, uint32_t table,
    uint32_t row)
{
    const uint32_t slot = planned.types[k];
    const uint32_t *index = test_get_sparse_index(api, slot);
    const uint32_t base = get_column_bases(api)[table
        * test_get_header(api)->types + slot];
    uint64_t id;

    memcpy(&id, api->shared_base + get_blocks(api)[table] + 8ull * row,
        sizeof(id));
    return (index[(uint32_t)id] == (planned.sizes[k] ? base + row
        * planned.sizes[k] : BRIDGE_CARRIED));
}

/*
** Whether each column of a type of the plan begins at its alignment. A tag that
** is not toggled has BRIDGE_CARRIED in each table that has it.
*/
static bool sees_columns(const test_api_t *api, uint32_t k)
{
    const bridge_header_t *h = test_get_header(api);
    const uint32_t *bases = get_column_bases(api);
    bool ok = true;

    for (uint32_t t = 1; ok && planned.aligns[k] && planned.types[k]
        < h->types && t < h->tables; t++)
        ok = planned.plain[k] ? bases[t * h->types + planned.types[k]]
            <= BRIDGE_CARRIED : bases[t * h->types + planned.types[k]]
            % planned.aligns[k] == 0;
    return (ok);
}

/* How many entities the index of a sparse set says that the set has. */
static uint32_t count_members(const test_api_t *api, uint32_t slot)
{
    const uint32_t *index = test_get_sparse_index(api, slot);
    const uint32_t entities = test_get_header(api)->entities;
    uint32_t n = 0;

    for (uint32_t i = 0; i < entities; i++)
        n += index[i] != 0;
    return (n);
}

/*
** Whether the index of a sparse set of the plan gives each of its rows, and
** nothing for an entity that is not in the set.
*/
static bool sees_set(const test_api_t *api, uint32_t k)
{
    const bridge_header_t *h = test_get_header(api);
    const uint32_t *bases = get_column_bases(api);
    uint32_t rows = 0;
    bool ok = true;

    if (!planned.sparse[k] || planned.types[k] >= h->types)
        return (true);
    for (uint32_t t = 1; t < h->tables; t++)
        for (uint32_t i = 0; ok && bases[t * h->types + planned.types[k]]
            && i < test_get_rows(api, &t); i++) {
            ok = sees_row(api, k, t, i);
            rows++;
        }
    return (ok && rows == count_members(api, planned.types[k]));
}

/* Notes that this instance queues a change before the next barrier. */
void planned_queue(const test_api_t *api)
{
    planned.queued = test_get_header(api)->barriers + 1;
}

/*
** Whether all the room of changes is left, after a barrier and before the
** first change. The changes of an observer can wait for the next barrier.
*/
static bool sees_room(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);

    return (planned.watcher_count || planned.raw_count
        || planned.queued == h->barriers + 1
        || h->changes_left == planned.room);
}

/*
** Whether the row of access of system k says what its terms say, and the
** index of the entities and of each sparse set is whole, and so are the columns
** and the room of changes.
*/
bool planned_see(const test_api_t *api, uint32_t k)
{
    const uint8_t *row = api->private_base + test_get_header(api)->access;
    const uint32_t places = planned.type_count < PLANNED_MOST
        ? planned.type_count : PLANNED_MOST;

    for (uint32_t i = 0; planned.asked_count[k] && i < places; i++)
        if (planned.types[i] < test_get_header(api)->types
            && row[planned.types[i]] != get_stated(k, planned.types[i]))
            return (false);
    for (uint32_t i = 0; planned.asked_count[k] && i < places; i++)
        if (!sees_set(api, i) || !sees_columns(api, i))
            return (false);
    return (sees_index(api) && sees_room(api));
}

/*
** The entities whose table has a column of the first type of the plan. Both
** the index of the entities and the bases of the columns can be old here.
*/
uint32_t planned_count_carriers(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_entity_t *e = (const void *)(api->shared_base
        + h->entity_index);
    const uint32_t *bases = get_column_bases(api);
    uint32_t count = 0;

    for (uint32_t i = 0; i < h->entities; i++)
        count += e[i].table && bases[e[i].table * h->types
            + planned.types[0]];
    return (count);
}
