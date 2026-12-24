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

/* The setting gives how many entities there are, with the values 1, 2, ... */
TEST(init)
{
    const bridge_given_t *given = (const bridge_given_t *)
        (api->private_base + test_get_header(api)->settings);
    num_t value = {};

    count = (uint32_t)given[0].v.i;
    runs = 0;
    num = TEST_COMPONENT(api, "cloner:Num", num_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    TEST_ADD_SYSTEM(api, "act", "update", nullptr, 0, &num, 1, nullptr, 0);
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

TEST(reload)
{
    return (0);
}

TEST(shutdown)
{
    return (0);
}
