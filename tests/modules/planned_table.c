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

/*
** Whether the row of access of system k says what its terms say. After the
** systems come the observers.
*/
bool planned_see_access(const test_api_t *api, uint32_t k)
{
    const uint8_t *row = api->private_base + test_get_header(api)->access;
    const uint32_t types = test_get_header(api)->types;
    bool ok = true;

    for (uint32_t i = 0; planned.asked_count[k] && i < planned.type_count
        && i < PLANNED_MOST; i++)
        ok &= planned.types[i] >= types || row[planned.types[i]]
            == get_stated(k, planned.types[i]);
    return (ok);
}

/* The number of a type in 1 of the lists of the header. */
static uint32_t get_number(const test_api_t *api, uint32_t list, uint32_t k)
{
    uint32_t v;

    memcpy(&v, api->private_base + list + 4u * planned.types[k], sizeof(v));
    return (v);
}

/*
** A cell that is not 0 has an entity, so its bit is on. A bit that is on has an
** entity that lives.
*/
static bool sees_cells(const test_api_t *api, uint32_t k)
{
    static const uint8_t zero[64];
    const uint32_t size = planned.sizes[k];
    const uint32_t cells = test_get_cells(api, planned.types[k]);
    const uint64_t *bits = test_get_bits(api, cells);
    const uint8_t *cell = api->shared_base + cells;
    const bridge_entity_t *e = get_entity_index(api);
    bool on;
    bool ok = true;

    for (uint32_t i = 0; size <= sizeof(zero)
        && i < test_get_header(api)->entities; i++) {
        on = bits[i / 64] >> i % 64 & 1;
        ok &= on ? e[i].generation && e[i].generation != UINT32_MAX
            : !memcmp(cell + i * size, zero, size);
    }
    return (ok);
}

/*
** Whether the record of the lists of a type, if it has one, tells its fields
** and has the cells after them: docs/extern/bridge_abi.h.md, *Lists*.
*/
static bool sees_record(const test_api_t *api, uint32_t k)
{
    const uint32_t at = get_number(api, test_get_header(api)->lists, k);
    const bridge_list_record_t *l = (const void *)(api->shared_base + at);
    const bridge_list_field_t *field = (const void *)(l + 1);
    bool ok = !at || (l->count && l->cells == at + sizeof(*l) + l->count
        * sizeof(*field));

    for (uint32_t i = 0; at && ok && i < l->count; i++)
        ok = field[i].item && !field[i].pad
            && field[i].field + sizeof(bridge_items_t) <= planned.sizes[k];
    return (ok);
}

/*
** Whether the header tells the size and the storage of each type of the plan,
** and that the module writes in place each type that has no reference. A
** type with a field of another type can have one there. A refused reload leaves
** the plan of another instance, which says nothing of this one.
*/
bool planned_see_table(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    bool ok = true;

    if (planned.home != api->private_base)
        return (true);
    for (uint32_t i = 0; ok && i < planned.type_count && i < PLANNED_MOST;
        i++)
        if (planned.aligns[i] && planned.types[i] < h->types)
            ok = get_number(api, h->stride, i) == planned.sizes[i]
                && get_number(api, h->kind, i) == planned.kinds[i]
                && (planned.nested[i] || get_number(api, h->write, i)
                    == !planned.refs[i])
                && sees_record(api, i)
                && (planned.kinds[i] != BRIDGE_DIRECT_INDEXED
                    || sees_cells(api, i));
    return (ok);
}

/*
** Changes the first item of a list: of the first type, a singleton, or of the
** first row that sa walks, whose head is at list. With 2 it changes an item in
** the row too. The run after it gives the item its old value again. A
** direct-indexed type has its value of entity 1 changed.
*/
void planned_flip_item(const test_api_t *api, uint8_t *list)
{
    const bridge_query_t *q = test_get_query(api, planned.systems[0]);
    const uint32_t at = get_number(api, test_get_header(api)->lists, 0);
    const bridge_list_record_t *l = (const void *)(api->shared_base + at);
    const bridge_list_cell_t *cell = (const void *)(api->shared_base
        + l->cells);
    uint64_t id = 0;

    if (planned.kinds[0] == BRIDGE_DIRECT_INDEXED)
        api->shared_base[test_get_cells(api, planned.types[0])
            + planned.sizes[0]] ^= 1;
    if (planned.kinds[0] != BRIDGE_SINGLETON && !list)
        return;
    if (planned.kinds[0] != BRIDGE_SINGLETON)
        memcpy(&id, api->shared_base + get_blocks(api)[test_get_span(api, q,
            0, 1)[0]], sizeof(id));
    cell += (uint32_t)id * l->count;
    if (cell->at)
        api->shared_base[cell->at] ^= 1;
    else if (list && planned.counted[2] == 2)
        list[sizeof(bridge_items_t)] ^= 1;
}
