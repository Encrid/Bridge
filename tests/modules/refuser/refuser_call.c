/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "refuser.h"

constexpr uint32_t MANY = 100;
constexpr uint32_t ROUNDS = 1 << 16;

static void call_stated(const test_api_t *api, refuser_t *p)
{
    static const char NAME[] = "foreign:Row";

    if (p->call == REFUSER_DECLARE)
        (void)api->declare(api, REFUSER_OUTSIDE);
    if (p->call == REFUSER_DECLARE_GRANT)
        (void)TEST_DECLARE_TAG(api, NAME, BRIDGE_DELETE, BRIDGE_TABLE);
    if (p->call == REFUSER_ADD_SYSTEM)
        (void)api->add_system(api, REFUSER_OUTSIDE);
    if (p->call == REFUSER_ADD_TWICE)
        refuser_add_system(api, p, "act");
    if (p->call == REFUSER_CONFLICT)
        refuser_add_system(api, p, "other");
    if (p->call == REFUSER_OBSERVE)
        (void)api->observe(api, REFUSER_OUTSIDE);
    if (p->call == REFUSER_DESCRIBE)
        (void)api->describe(api, REFUSER_OUTSIDE);
    if (p->call == REFUSER_FIND)
        (void)api->find(api, REFUSER_OUTSIDE);
    if (p->call == REFUSER_QUEUED)
        (void)api->queued(api, REFUSER_OUTSIDE, 1024);
    if (p->call == REFUSER_HOLDERS)
        (void)api->holders(api, REFUSER_OUTSIDE);
}

static void call_attach(const test_api_t *api, refuser_t *p)
{
    static const uint32_t items[4] = { 9, 9, 9, 9 };
    row_t row = { .x = 1 };
    bag_t bag = { .items = { .head = { 0, 4 } },
        .name = { REFUSER_OUTSIDE, 3 } };

    if (p->call == REFUSER_ATTACH_SLOT)
        api->attach(api, p->id, 999, BRIDGE_ZEROED);
    if (p->call == REFUSER_ATTACH_VALUE)
        api->attach(api, p->id, p->slot[REFUSER_ROW], REFUSER_OUTSIDE);
    if (p->call == REFUSER_ATTACH_ITEMS) {
        bag.items.head.at = test_put(api, items, sizeof(items));
        TEST_ATTACH(api, p->id, p->slot[REFUSER_BAG], bag);
    }
    for (uint32_t i = 0; p->call == REFUSER_CHANGES && i < ROUNDS; i++)
        TEST_ATTACH(api, p->id, p->slot[REFUSER_ROW], row);
}

static void call_change(const test_api_t *api, refuser_t *p)
{
    if (p->call == REFUSER_DESTROY)
        api->destroy(api, 0);
    if (p->call == REFUSER_DETACH)
        api->detach(api, p->id, 999);
    if (p->call == REFUSER_ALLOC)
        (void)api->alloc(api, 1 << 20);
    if (p->call == REFUSER_RESIZE)
        api->resize(api, REFUSER_OUTSIDE);
    if (p->call == REFUSER_RESIZE_ROOM)
        api->resize(api, TEST_STATE(api, bridge_resize_t,
            p->slot[REFUSER_BAG], p->id, (uint32_t)offsetof(bag_t, items),
            1 << 28));
    if (p->call == REFUSER_SEND)
        api->send(api, 999, BRIDGE_ZEROED);
    for (uint32_t i = 0; p->call == REFUSER_SPAWN && i < MANY; i++)
        (void)api->spawn(api);
}

static void call_clone(const test_api_t *api, const refuser_t *p)
{
    uint64_t from[MANY];
    uint32_t count = p->call == REFUSER_CLONE_ID ? 2 : MANY;
    uint32_t at;
    uint32_t out;

    if (p->call == REFUSER_CLONE)
        (void)api->clone(api, REFUSER_OUTSIDE);
    if (p->call != REFUSER_CLONE_ID && p->call != REFUSER_CLONE_SHORT)
        return;
    for (uint32_t i = 0; i < MANY; i++)
        from[i] = p->id;
    from[1] = p->call == REFUSER_CLONE_ID ? 0 : p->id;
    at = test_put(api, from, sizeof(from));
    out = test_put(api, from, sizeof(from));
    (void)api->clone(api, TEST_STATE(api, bridge_clone_t, count, at, out));
}

static void clone_foreign(const test_api_t *api, const refuser_t *p)
{
    const uint32_t at = test_put(api, &p->foreign, sizeof(p->foreign));

    (void)api->clone(api, TEST_STATE(api, bridge_clone_t, 1, at, at));
}

/* Makes the call, and gives what init or act gives after it. */
int refuser_call(const test_api_t *api, refuser_t *p)
{
    row_t row = { .x = 1 };

    for (uint32_t i = 0; p->call == REFUSER_SPAWN && i < p->good; i++)
        (void)api->spawn(api);
    if (p->call == REFUSER_LATER_DESTROY && p->refuse)
        api->destroy(api, p->foreign);
    if (p->call == REFUSER_LATER_ATTACH && p->refuse)
        TEST_ATTACH(api, p->foreign, p->slot[REFUSER_ROW], row);
    if (p->call == REFUSER_LATER_CLONE && p->refuse)
        clone_foreign(api, p);
    if (p->call == REFUSER_NONE || p->call >= REFUSER_LATER_DESTROY)
        return (0);
    if (!p->refuse || p->call == REFUSER_STATUS)
        return (3);
    call_stated(api, p);
    call_attach(api, p);
    call_change(api, p);
    call_clone(api, p);
    return (0);
}
