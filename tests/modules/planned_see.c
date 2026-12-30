/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"
#include "reach.h"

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
** Whether the bits of a toggle begin at a word, and as many of its rows are on
** as its count says: docs/extern/bridge_abi.h.md, *Storage layouts*.
*/
static bool sees_words(const test_api_t *api, uint32_t k, uint32_t table)
{
    const uint32_t base = get_column_bases(api)[table
        * test_get_header(api)->types + planned.types[k]];
    const uint32_t rows = test_get_rows(api, &table);
    uint32_t at[2];
    uint32_t on = 0;

    if (planned.kinds[k] != BRIDGE_TOGGLE || base <= BRIDGE_EMPTY_COLUMN)
        return (true);
    memcpy(at, api->shared_base + base - 16, sizeof(at));
    for (uint32_t i = 0; i < rows; i++)
        on += api->shared_base[at[0] + i / 8] >> i % 8 & 1;
    return (at[0] % sizeof(uint64_t) == 0 && on == at[1]);
}

/*
** Whether each column of a type of the plan begins at its alignment, and a
** table with no block has none. A tag that is not toggled has BRIDGE_CARRIED in
** each table that has it.
*/
static bool sees_columns(const test_api_t *api, uint32_t k)
{
    const bridge_header_t *h = test_get_header(api);
    const uint32_t *bases = get_column_bases(api) + planned.types[k];
    uint32_t base;
    bool ok = true;

    for (uint32_t t = 1; ok && planned.aligns[k] && planned.types[k]
        < h->types && t < h->tables; t++) {
        base = bases[t * h->types];
        ok = (get_blocks(api)[t] || base <= BRIDGE_EMPTY_COLUMN)
            && (planned.plain[k] ? base <= BRIDGE_CARRIED
                : base % planned.aligns[k] == 0) && sees_words(api, k, t);
    }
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
    planned.noted.queued = test_get_header(api)->barriers + 1;
}

/*
** Whether what is left of the room of changes, and what waits in the queue, are
** all of the room. It is so at each time, also after an image. A call that
** Bridge refused ends the calls of its function, so a plan with raw calls does
** not ask.
*/
bool planned_see_room(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);

    return (planned.raw_count || h->changes_left + api->queued(api,
        h->scratch, 0) == planned.room);
}

/*
** Whether all the room of changes is left, after a barrier and before the
** first change. The changes of an observer can wait for the next barrier.
*/
static bool sees_room(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);

    return (planned.watcher_count || planned.raw_count
        || planned.noted.queued == h->barriers + 1
        || h->changes_left == planned.room);
}

/*
** Whether a barrier ended the use of the scratch arena, before the first
** system of the module after it. Each slice of a system but the first one has
** an arena of its own. An actor puts what it states in the arena first.
*/
bool planned_see_scratch(const test_api_t *api, uint32_t k)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_slice_t *s = (const bridge_slice_t *)(api->private_base
        + BRIDGE_SLICE_AT);
    const bool first = !(planned.sliced[k] && s->slice)
        && !planned.actor_count && planned.noted.drained != h->barriers + 1;

    if (first)
        planned.noted.drained = h->barriers + 1;
    return (!first || !h->scratch_used);
}

/* Whether each observer slot is empty that the last barrier did not fill. */
static bool sees_lists(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_list_t *lists = (const bridge_list_t *)(api->private_base
        + h->observers);
    bool ok = true;

    for (uint32_t i = 0; ok && i < planned.watcher_count
        && i < PLANNED_WATCHERS; i++)
        ok = !lists[planned.watchers[i]].count
            || planned.noted.told[i] == h->barriers;
    return (ok);
}

/* Whether the bytes that alloc just gave lie in a range that the module owns. */
bool planned_see_share(const test_api_t *api, uint32_t at, uint32_t len)
{
    const uint32_t *owned = (const uint32_t *)(api->private_base
        + test_get_header(api)->owned);
    bool in = !len || owned[0] == BRIDGE_OWNED_CAP;

    for (uint32_t i = 0; !in && i < owned[0]; i++)
        in = at >= owned[1 + 2 * i] && at + len
            <= owned[1 + 2 * i] + owned[2 + 2 * i];
    return (in);
}

/*
** Whether the bounds of the arena and of the heap hold nothing of the other
** or of the index, the slice of this instance is one of its slices, and the
** first barrier took the settings away.
*/
static bool sees_bounds(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_slice_t *s = (const bridge_slice_t *)(api->private_base
        + BRIDGE_SLICE_AT);
    const uint32_t end = h->entity_index + h->entities
        * (uint32_t)sizeof(bridge_entity_t);

    return (h->arena_lo >= end && h->arena_hi >= h->arena_lo
        && h->heap_lo >= end && h->heap_hi >= h->heap_lo
        && (h->heap_lo >= h->arena_hi || h->arena_lo >= h->heap_hi)
        && !h->settings && !h->setting_count
        && (h->size < BRIDGE_HEADER_SPLIT || s->slice < s->slices));
}

/*
** Whether each region of the spans begins where the one before it ends:
** docs/extern/bridge_abi.h.md, *The span region*.
*/
static bool sees_regions(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    const uint32_t size = 4 * h->types;

    return (h->kept == h->column_base + size * h->tables
        && h->stride == h->kept + size && h->write == h->stride + size
        && h->kind == h->write + size && h->lists == h->kind + size
        && h->owned == h->lists + size);
}

/* Whether this instance is a slice, and a system runs in all of them. */
static bool is_slice(const test_api_t *api)
{
    const bridge_slice_t *s = (const bridge_slice_t *)(api->private_base
        + BRIDGE_SLICE_AT);

    return (test_get_header(api)->size >= BRIDGE_HEADER_SPLIT
        && s->slices > 1);
}

/*
** Whether the index of the entities and of each sparse set is whole, and so are
** the columns and the regions, and each way to read gives the same rows.
*/
bool planned_see_whole(const test_api_t *api)
{
    for (uint32_t i = 0; i < planned.type_count && i < PLANNED_MOST; i++)
        if (!sees_set(api, i) || !sees_columns(api, i)
            || !planned_see_kept(api, i))
            return (false);
    for (uint32_t k = 0; k < planned.system_count && k < PLANNED_MOST; k++)
        if (!planned_see_ways(api, k))
            return (false);
    return (sees_index(api) && sees_regions(api)
        && (test_get_header(api)->entities || planned_see_share(api,
            planned.share[0], planned.share_len)));
}

/*
** Whether a shutdown has a whole view: planned_see_whole. One that no barrier
** saw has the view of an empty world, and its own share. After an image, the
** share can be at another place. A new instance of the same file has its plan in
** the place of the plan of this one, which comes back for the time of this call.
*/
bool planned_see_rows(const test_api_t *api)
{
    const uint8_t *home = planned.home;
    bool ok;

    if (home != api->private_base && !planned_swap_plan(api->private_base))
        return (false);
    ok = planned_see_whole(api) && (!planned.grows[1]
        || planned_see_lists(api));
    if (home != api->private_base)
        (void)planned_swap_plan(home);
    planned_drop_plan(api->private_base);
    return (ok);
}

/*
** Whether the row of access of system k says what its terms say, also in each
** slice, since each slice has its own header and its own spans. And whether the
** index of the entities and of each sparse set is whole, and so are the
** columns, the room of changes, the observer slots, the bounds and the regions.
*/
bool planned_see(const test_api_t *api, uint32_t k)
{
    const uint32_t places = planned.type_count < PLANNED_MOST
        ? planned.type_count : PLANNED_MOST;
    const bool mine = planned.home == api->private_base;

    if ((mine || is_slice(api)) && !planned_see_access(api, k))
        return (false);
    for (uint32_t i = 0; mine && planned.asked_count[k] && i < places; i++)
        if (!sees_set(api, i) || !sees_columns(api, i))
            return (false);
    if (mine)
        planned_note_ids(api);
    return (sees_index(api) && sees_room(api) && planned_see_room(api)
        && sees_lists(api) && sees_bounds(api) && sees_regions(api));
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

/*
** Says "living" with how many entities the index tells and a sum of their ids.
** Then "unborn" with how many entries have the generation 0: no entity had one
** of these ids yet.
*/
void planned_say_living(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_entity_t *e = (const void *)(api->shared_base
        + h->entity_index);
    uint32_t count = 0;
    uint32_t sum = 0;
    uint32_t unborn = 0;

    for (uint32_t i = 1; i < h->entities; i++) {
        unborn += !e[i].generation;
        if (!e[i].generation || e[i].generation == UINT32_MAX)
            continue;
        count++;
        sum += (e[i].generation ^ i << 8) * 0x9e3779b1u;
    }
    planned_say(api, "living", count, sum);
    planned_say(api, "unborn", unborn, 0);
}
