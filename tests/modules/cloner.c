/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_module.h"

#define NUM_FIELDS { uint32_t n; }

BRIDGE_SCHEMA_STRUCT_TYPE(num_t, NUM_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(num_t, NUM_FIELDS);

constexpr uint32_t MOST = 16;

static uint64_t ids[MOST];
static uint32_t num;
static uint32_t count;
static uint32_t runs;
static uint32_t doomed;

/*
** The settings are count, how many entities there are, then doomed and
** first, which a world without a reload leaves out. Gives first.
*/
static uint32_t start(const test_api_t *api)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_given_t *given = (const bridge_given_t *)
        (api->private_base + h->settings);

    count = (uint32_t)given[0].v.i;
    doomed = h->setting_count == 3 ? (uint32_t)given[1].v.i : 0;
    runs = 0;
    num = TEST_COMPONENT(api, "cloner:Num", num_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    TEST_ADD_SYSTEM(api, "act", "update", nullptr, 0, &num, 1, nullptr, 0);
    return (h->setting_count == 3 ? (uint32_t)given[2].v.i : 0);
}

/* The entities have the values 1, 2, ... */
TEST(init)
{
    num_t value = {};

    (void)start(api);
    for (uint32_t i = 0; i < count; i++) {
        ids[i] = api->spawn(api);
        value.n = i + 1;
        TEST_ATTACH(api, ids[i], num, value);
    }
    return (0);
}

/*
** Clones the entities in 1 call. The new ids go to a place that moves by 1 id
** at each run, from before the sources to after them. So most runs share
** bytes between the 2 lists. Says each new id with the place of its source.
*/
TEST(act)
{
    const uint32_t size = count * (uint32_t)sizeof(*ids);
    const uint64_t room[3 * MOST] = {};
    const uint32_t from = test_put(api, room, 3 * size) + size;
    const uint32_t out = from - size + runs * (uint32_t)sizeof(*ids);
    bridge_line_t line = { "clone", 5, 0, 0 };
    uint64_t id;

    memcpy(api->private_base + from, ids, size);
    (void)api->clone(api, TEST_STATE(api, bridge_clone_t, count, from, out));
    for (uint32_t i = 0; i < count; i++) {
        memcpy(&id, api->private_base + out + 8u * i, sizeof(id));
        line.a0 = i;
        line.a1 = (uint32_t)id;
        test_log(api, BRIDGE_LOG_INFO, &line);
    }
    runs++;
    return (0);
}

/* The new instance clones the entities, whose first index is first. */
TEST(reload)
{
    const uint32_t first = start(api);

    for (uint32_t i = 0; i < count; i++)
        ids[i] = 1ull << 32 | (first + i);
    return (module_act(api));
}

/*
** The old instance takes 1 id, after those that the new one took for its
** clones. For each bit i of doomed it destroys the id i + 1 before its own.
*/
TEST(shutdown)
{
    uint64_t id;

    if (!doomed)
        return (0);
    id = api->spawn(api);
    for (uint32_t i = 0; i < count; i++)
        if (doomed >> i & 1)
            api->destroy(api, id - 1 - i);
    return (0);
}
