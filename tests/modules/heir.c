/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_module.h"

/*
** The owner declares 4 types, 1 for each storage, and each has 2 lists and
** a reference. The heir finds them, so they stay in the world when the owner
** goes. Both declare the settings of the owner, so that value stays too. Only
** the heir declares heir:Tie, which takes references of the budget.
*/
constexpr uint32_t FOUND = 4;
constexpr uint32_t BYTES = 32;

static const char DESC[] = "{ bridge_text_t text; bridge_ref_clear_t who; "
    "int32_t n; bridge_text_t more; }";

static uint32_t declare(const test_api_t *api, const char *name,
    enum bridge_storage storage)
{
    const uint32_t len = (uint32_t)strlen(name);

    return (api->declare(api, TEST_STATE(api, bridge_declaration_t,
        test_put(api, name, len), len, BRIDGE_STRUCT, BYTES, 8,
        test_put(api, DESC, sizeof(DESC) - 1), sizeof(DESC) - 1,
        BRIDGE_STRIP, storage, BRIDGE_ON_DESTROY_REMOVE,
        BRIDGE_ON_CLONE_COPY)));
}

TEST(init)
{
    static const struct {
        const char *name;
        enum bridge_storage storage;
    } TYPE[FOUND] = {
        { "heir:Row", BRIDGE_TABLE },
        { "heir:Near", BRIDGE_SPARSE_SET },
        { "heir:Cell", BRIDGE_DIRECT_INDEXED },
        { "heir:World", BRIDGE_SINGLETON }
    };
    uint32_t lost = 0;

    (void)declare(api, "heir:Own", BRIDGE_SINGLETON);
#ifndef OWNER
    (void)declare(api, "heir:Tie", BRIDGE_TABLE);
#endif
    for (uint32_t i = 0; i < FOUND; i++) {
#ifdef OWNER
        (void)declare(api, TYPE[i].name, TYPE[i].storage);
#else
        lost += api->find(api, TEST_STATE(api, bridge_lookup_t,
            test_put(api, TYPE[i].name, strlen(TYPE[i].name)),
            (uint32_t)strlen(TYPE[i].name), 0, 0, 0)) == BRIDGE_NO_SLOT;
#endif
    }
    return ((int)lost);
}

TEST(reload)
{
    (void)api;
    return (1);
}

TEST(shutdown)
{
    return (0);
}
