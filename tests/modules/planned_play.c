/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "planned.h"

/* Keeps a new id, and says it: "made" with the generation and the index. */
static void keep_id(const test_api_t *api, uint64_t id)
{
    if (planned.made_count < PLAYED_MADE)
        planned.made[planned.made_count++] = id;
    planned_say(api, "made", (uint32_t)(id >> 32), (uint32_t)id);
}

/*
** Clones the w[2] entities from the turn w[1], in 1 call, or the last ones
** if there are fewer from there on. A call gives their count, or 0 if it is
** refused.
*/
static void clone(const test_api_t *api, const uint32_t *w)
{
    const uint32_t count = w[2] % 8;
    const uint32_t last = planned.made_count - count;
    const uint32_t from = test_put(api, &planned.made[w[1] < last ? w[1]
        : last], 8 * count);
    const uint32_t out = test_put(api, &planned.made[0], 8 * count);
    uint32_t got;
    uint64_t id;

    if (planned.made_count <= count)
        return;
    got = api->clone(api, TEST_STATE(api, bridge_clone_t, count, from, out));
    if (got && got != count)
        planned_say(api, "strange memory", got, 8);
    for (uint32_t i = 0; i < count; i++) {
        memcpy(&id, api->private_base + out + 8 * i, sizeof(id));
        keep_id(api, id);
    }
}

/* The holders of an entity in a list with room for most ids, or their count. */
static uint32_t read_holders(const test_api_t *api, uint32_t slot,
    uint64_t id, uint32_t out, uint32_t most)
{
    return (api->holders(api, TEST_STATE(api, bridge_holders_t, slot, id,
        out, 8 * most)));
}

/*
** Says "holders" with how many there are and a sum of their ids. The list has
** room for as many as a list of no room tells, which writes nothing. A later
** entity of the same index has none, as the ids of the holders name this one.
*/
static void tell_holders(const test_api_t *api, uint32_t slot, uint64_t id)
{
    const uint64_t room[2 * PLAYED_MADE] = {};
    const uint32_t out = test_put(api, room, sizeof(room));
    const bool later = read_holders(api, slot, id + (1ull << 32), out,
        2 * PLAYED_MADE) != 0;
    const uint32_t count = later ? 0 : read_holders(api, slot, id, out, 0);
    const bool wrote = memcmp(api->private_base + out, room, sizeof(room));
    const uint32_t n = later || count > 2 * PLAYED_MADE ? UINT32_MAX
        : read_holders(api, slot, id, out, count);
    uint32_t sum = wrote;
    uint32_t low;

    for (uint32_t i = 0; i < n && i < 2 * PLAYED_MADE; i++) {
        memcpy(&low, api->private_base + out + 8 * i, sizeof(low));
        sum += low * 0x9e3779b1u;
    }
    planned_say(api, "holders", n, sum);
}

/*
** Finds the type p?:T? by its name, with the letter w[3] and the digit w[1], and
** says "found" with 1 if that is the slot of the type w[2] of the module.
*/
static void find(const test_api_t *api, const uint32_t *w)
{
    char name[] = "pa:T0";
    uint32_t slot;

    name[1] = (char)(name[1] + w[3]);
    name[4] = (char)(name[4] + w[1]);
    slot = api->find(api, TEST_STATE(api, bridge_lookup_t, test_put(api, name,
        sizeof(name) - 1), sizeof(name) - 1, UINT32_MAX, 0, 0));
    planned_say(api, "found", slot == planned.types[w[2] % PLANNED_MOST], 0);
}

static void change(const test_api_t *api, const uint32_t *w, uint64_t id)
{
    const uint32_t slot = planned.types[w[2] % PLANNED_MOST];
    const played_layout_t *l = &PLAYED[planned.layouts[w[2] % PLANNED_MOST]];

    if (w[0] == PLAYED_ATTACH)
        api->attach(api, id, slot, planned_put_value(api, w[2], w[3]));
    else if (w[0] == PLAYED_DETACH)
        api->detach(api, id, slot);
    else if (w[0] == PLAYED_RESIZE)
        api->resize(api, TEST_STATE(api, bridge_resize_t, slot, id,
            l->list - 1u, w[3]));
    else if (w[0] == PLAYED_SEND)
        api->send(api, slot, planned_put_value(api, w[2], w[3]));
    else if (w[0] == PLAYED_HOLDERS)
        tell_holders(api, slot, id);
}

/* Makes 1 call: a number of enum played_call, an entity, a type, a seed. */
void planned_play(const test_api_t *api, const uint32_t *w)
{
    const uint64_t id = played_id(planned.made, planned.made_count, w[1]);

    planned_queue(api);
    if (w[0] == PLAYED_SPAWN)
        keep_id(api, api->spawn(api));
    else if (w[0] == PLAYED_CLONE)
        clone(api, w);
    else if (w[0] == PLAYED_DESTROY)
        api->destroy(api, id);
    else if (w[0] == PLAYED_FIND)
        find(api, w);
    else
        change(api, w, id);
}
