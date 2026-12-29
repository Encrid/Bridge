/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "refuser.h"

/*
** A module that works in each kind of storage, and then makes 1 call that
** Bridge refuses, at its init, at its reload or at the first run of act.
** The settings name the call. With the setting "refuse" at 0, act makes the
** good part of the call alone and gives the status of a failure, as the
** twin of a refused call.
*/
static void read_settings(const test_api_t *api, refuser_t *p)
{
    const bridge_header_t *h = test_get_header(api);
    const bridge_given_t *list = (const bridge_given_t *)
        (api->private_base + h->settings);
    uint32_t *const words[4] = { &p->call, &p->when, &p->good, &p->refuse };

    *p = (refuser_t){};
    for (uint32_t i = 0; i < h->setting_count && i < 4; i++)
        *words[i] = (uint32_t)list[i].v.i;
    if (h->setting_count > 4)
        p->foreign = (uint64_t)list[4].v.i;
}

static uint32_t declare(const test_api_t *api, const char *name, bool bag,
    enum bridge_storage storage)
{
    const char *desc = bag ? bag_t_desc : only_t_desc;
    uint32_t len = (uint32_t)strlen(name);
    uint32_t desc_len = (uint32_t)strlen(desc);

    return (api->declare(api, TEST_STATE(api, bridge_declaration_t,
        test_put(api, name, len), len, BRIDGE_STRUCT,
        bag ? sizeof(bag_t) : sizeof(only_t),
        bag ? alignof(bag_t) : alignof(only_t),
        test_put(api, desc, desc_len), desc_len, BRIDGE_DELETE, storage,
        BRIDGE_ON_DESTROY_REMOVE, BRIDGE_ON_CLONE_COPY)));
}

void refuser_add_system(const test_api_t *api, const refuser_t *p,
    const char *name)
{
    uint32_t len = (uint32_t)strlen(name);

    (void)api->add_system(api, TEST_STATE(api, bridge_system_statement_t,
        test_put(api, name, len), len, test_put(api, "update", 6), 6,
        test_put(api, "", 0), 0,
        TEST_PUT_SLOTS(api, p->slot, REFUSER_SLOTS), REFUSER_SLOTS, 0, 0,
        BRIDGE_IDLE_RUN, BRIDGE_RUN_SHARED));
}

/* It takes 64 bytes, as start does, so the use of its share ends at a chunk. */
static void work(const test_api_t *api, refuser_t *p)
{
    static const uint32_t items[4] = { 3, 4, 5, 6 };
    row_t row = { .x = 7 };
    only_t only = { 11 };
    one_t one = { .n = 11 };
    bag_t bag = { .items = { .head = { 0, 4 } }, .name = { 0, 2 } };
    uint32_t at = api->alloc(api, 64);

    memset(api->shared_base + at, 0x5A, 64);
    p->id = api->spawn(api);
    TEST_ATTACH(api, p->id, p->slot[REFUSER_ROW], row);
    TEST_ATTACH(api, p->id, p->slot[REFUSER_NEAR], only);
    TEST_ATTACH(api, p->id, p->slot[REFUSER_CELL], only);
    TEST_ATTACH(api, p->id, p->slot[REFUSER_LIT], only);
    TEST_ATTACH(api, 0, p->slot[REFUSER_ONE], one);
    bag.items.head.at = test_put(api, items, sizeof(items));
    bag.name.at = test_put(api, "ab", 2);
    TEST_ATTACH(api, p->id, p->slot[REFUSER_BAG], bag);
    api->send(api, p->slot[REFUSER_HIT], test_lend(api, &only,
        sizeof(only)));
}

/*
** Leaves 64 bytes of the arena as they are, or fills them if it refuses. A
** wide row has no room in the columns, so its module does no work.
*/
static int start(const test_api_t *api)
{
    refuser_t *p = refuser_get(api);
    uint32_t at;

    read_settings(api, p);
    p->slot[REFUSER_LIT] = declare(api, REFUSER_NAME("Lit"), false,
        BRIDGE_TOGGLE);
    p->slot[REFUSER_ROW] = TEST_COMPONENT(api, REFUSER_NAME("Row"), wide_t,
        BRIDGE_DELETE, ROW_KEPT);
    p->slot[REFUSER_NEAR] = declare(api, REFUSER_NAME("Near"), false,
        BRIDGE_SPARSE_SET);
    p->slot[REFUSER_CELL] = declare(api, REFUSER_NAME("Cell"), false,
        BRIDGE_DIRECT_INDEXED);
    p->slot[REFUSER_ONE] = TEST_COMPONENT(api, REFUSER_NAME("One"), one_t,
        BRIDGE_DELETE, BRIDGE_SINGLETON);
    p->slot[REFUSER_BAG] = declare(api, REFUSER_NAME("Bag"), true,
        BRIDGE_TABLE);
    p->slot[REFUSER_HIT] = declare(api, REFUSER_NAME("Hit"), false,
        BRIDGE_MESSAGE);
    refuser_add_system(api, p, "act");
    if (sizeof(wide_t) > sizeof(row_t))
        return (0);
    work(api, p);
    at = api->alloc(api, 64);
    if (p->refuse && p->when == REFUSER_START)
        memset(api->shared_base + at, 0xA5, 64);
    return (p->when == REFUSER_START ? refuser_call(api, p) : 0);
}

TEST(init)
{
    return (start(api));
}

TEST(reload)
{
    return (start(api));
}

/*
** Each second run destroys the entity of the run before it. So the table of
** a bag and a light has a row after 1 run and none after the next, while
** each fourth run makes an entity that has a row too.
*/
TEST(act)
{
    refuser_t *p = refuser_get(api);
    row_t row = { .x = (int32_t)++p->runs };

    if (p->runs % 2 == 0)
        api->destroy(api, p->id);
    p->id = api->spawn(api);
    api->attach(api, p->id, p->slot[REFUSER_LIT], BRIDGE_ZEROED);
    if (p->runs % 2 == 0)
        TEST_ATTACH(api, p->id, p->slot[REFUSER_ROW], row);
    if (p->runs % 4 != 2)
        api->attach(api, p->id, p->slot[REFUSER_BAG], BRIDGE_ZEROED);
    if (p->runs != 1 || p->when != REFUSER_ACT)
        return (0);
    return (refuser_call(api, p));
}

/* The system that conflicts with act, which states no order of them. */
TEST(other)
{
    return (0);
}

TEST(shutdown)
{
    return (0);
}
