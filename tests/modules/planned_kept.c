/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"
#include "reach.h"

constexpr uint32_t KEPT_IDS = 8;
constexpr uint32_t KEPT_PLANS = 64;

/*
** The memory of the library stays from one instance to the next. So it holds
** the last ids that a system saw, as a share or a save does, and the plan of
** each instance before the last one that still lives.
*/
static uint64_t ids[KEPT_IDS];
static uint32_t noted;
static planned_t plans[KEPT_PLANS];

static planned_t *find_plan(const uint8_t *home)
{
    planned_t *p = plans;

    while (p < plans + KEPT_PLANS && p->home != home)
        p++;
    return (p < plans + KEPT_PLANS ? p : nullptr);
}

/*
** An instance whose load failed has no shutdown, so its plan stays. The oldest
** plan goes when there is no place. If its instance still lives, the shutdown of
** that one has no plan, and says so.
*/
static planned_t *find_oldest(void)
{
    planned_t *p = plans;

    for (uint32_t i = 1; i < KEPT_PLANS; i++)
        p = plans[i].turn < p->turn ? &plans[i] : p;
    return (p);
}

/*
** The instance ends, or a new one has its place: no plan is of it then. Each time
** that the plan of now comes back, bridge_test_turn, the copy of it here stays. So
** an instance can have more than 1.
*/
void planned_drop_plan(const uint8_t *home)
{
    for (planned_t *p = find_plan(home); p; p = find_plan(home))
        p->home = nullptr;
    if (planned.home == home)
        planned.ended = true;
}

/*
** Keeps the plan for its instance, in a free place. One that ends without a
** shutdown leaves its plan, so the oldest place is the next if none is free.
*/
void planned_keep_plan(const test_api_t *api)
{
    planned_t *p;

    planned_drop_plan(api->private_base);
    if (!planned.home || planned.ended)
        return;
    p = find_plan(nullptr);
    *(p ? p : find_oldest()) = planned;
}

/*
** Changes the plan for the one of this instance, or back with the same call.
** Gives false if this instance has none: more came after it than have room.
*/
bool planned_swap_plan(const uint8_t *home)
{
    planned_t *p = find_plan(home);
    const planned_t was = planned;

    if (!p)
        return (false);
    planned = *p;
    *p = was;
    return (true);
}

void planned_note_ids(const test_api_t *api)
{
    const bridge_entity_t *e = get_entity_index(api);

    for (uint32_t i = 1; i < test_get_header(api)->entities; i++)
        if (e[i].table)
            ids[noted++ % KEPT_IDS] = (uint64_t)e[i].generation << 32 | i;
}

/*
** The value of a component of an entity, or 0: find_value of
** docs/extern/bridge_abi.h.md, *bridge_entity_t*, and its index for a set.
*/
static uint32_t find_value(const test_api_t *api, uint64_t id, uint32_t slot)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_entity_t *e = get_entity_index(api) + (uint32_t)id;
    const uint32_t *stride = (const uint32_t *)(api->private_base
        + h->stride);
    uint32_t base;

    if ((uint32_t)id >= h->entities || e->generation != id >> 32
        || e->table >= h->tables)
        return (0);
    if (get_kind(api, slot) == BRIDGE_SPARSE_SET)
        return (test_get_sparse_index(api, slot)[(uint32_t)id]);
    base = get_column_bases(api)[e->table * h->types + slot];
    return (base ? base + e->row * stride[slot] : 0);
}

/* The same place by a walk of all tables. It counts the rows with the type. */
static uint32_t walk_value(const test_api_t *api, uint64_t id, uint32_t slot,
    uint32_t *count)
{
    const bridge_header_t *h = test_get_header(api);
    const uint32_t size = ((const uint32_t *)(api->private_base
        + h->stride))[slot];
    uint32_t at = 0;
    uint32_t base;
    uint64_t row;

    *count = 0;
    for (uint32_t t = 1; t < h->tables; t++) {
        base = get_column_bases(api)[t * h->types + slot];
        for (uint32_t r = 0; base && r < test_get_rows(api, &t); r++) {
            memcpy(&row, api->shared_base + get_blocks(api)[t] + 8ull * r,
                sizeof(row));
            at = row == id ? base + r * size : at;
            ++*count;
        }
    }
    return (at);
}

/* The holders of an entity, with the scratch arena as it was. */
static uint32_t count_holders(const test_api_t *api, uint32_t slot,
    uint64_t id)
{
    bridge_header_t *h = test_get_header(api);
    const uint32_t used = h->scratch_used;
    uint32_t count;

    if (h->scratch_len - used < 2 * sizeof(bridge_holders_t))
        return (0);
    count = api->holders(api, TEST_STATE(api, bridge_holders_t, slot, id,
        h->scratch, 0));
    h->scratch_used = used;
    return (count);
}

/*
** Whether each id that a system saw before gives the row that a walk gives, or
** none. And no more entities hold it than have a row.
*/
bool planned_see_kept(const test_api_t *api, uint32_t k)
{
    const uint32_t slot = planned.types[k];
    uint32_t count;
    bool ok = true;

    if (slot >= test_get_header(api)->types || get_kind(api, slot)
        > BRIDGE_TOGGLE)
        return (true);
    for (uint32_t i = 0; ok && i < KEPT_IDS; i++) {
        ok = find_value(api, ids[i], slot)
            == walk_value(api, ids[i], slot, &count);
        ok = ok && (!planned.refs[k] || !ids[i]
            || count_holders(api, slot, ids[i]) <= count);
    }
    return (ok);
}
