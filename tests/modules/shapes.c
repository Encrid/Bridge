/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_module.h"

/*
** Declares 8 types, each of another shape. Each variant gives the shapes to
** the names in another order, so a type of one variant takes the id that a
** type of another shape had before it.
*/
#ifndef TURN
    #define TURN 0
#endif

constexpr uint32_t SHAPES = 8;
constexpr uint32_t TABLES = 6;
constexpr uint32_t EACH = 3;

static const struct {
    const char *desc;
    uint32_t size;
    enum bridge_storage storage;
} SHAPE[SHAPES] = {
    { "{ int32_t x; }", 4, BRIDGE_TABLE },
    { "{ int32_t x; int32_t y; int32_t z; int32_t w; }", 16, BRIDGE_TABLE },
    { "", 0, BRIDGE_TABLE },
    { "{ int32_t x; int32_t y; int32_t z; int32_t w; }", 16, BRIDGE_TOGGLE },
    { "", 0, BRIDGE_TOGGLE },
    { "{ int32_t x; }", 4, BRIDGE_TOGGLE },
    { "{ int32_t x; }", 4, BRIDGE_DIRECT_INDEXED },
    { "{ int32_t x; int32_t y; }", 8, BRIDGE_DIRECT_INDEXED }
};

/* The types with rows in a table stay the first 6, so each turn has as many. */
static uint32_t shape_of(uint32_t i)
{
    return (i < TABLES ? (i + TURN) % TABLES : TABLES + (i + TURN) % 2u);
}

static uint32_t declare(const test_api_t *api, uint32_t i)
{
    const uint32_t k = shape_of(i);
    const char name[] = { 's', 'h', 'a', 'p', 'e', ':', 'T',
        (char)('0' + i) };
    const uint32_t len = (uint32_t)strlen(SHAPE[k].desc);

    return (api->declare(api, TEST_STATE(api, bridge_declaration_t,
        test_put(api, name, sizeof(name)), sizeof(name), len ? BRIDGE_STRUCT
        : BRIDGE_TAG, SHAPE[k].size, len ? 4 : 1, len ? test_put(api,
        SHAPE[k].desc, len) : 0, len, BRIDGE_DELETE, SHAPE[k].storage,
        BRIDGE_ON_DESTROY_REMOVE, BRIDGE_ON_CLONE_COPY)));
}

static void attach(const test_api_t *api, const uint32_t *slot, uint64_t id,
    uint32_t i)
{
    const uint32_t k = shape_of(i);
    const uint32_t value[4] = { (uint32_t)id, i + 1u, (uint32_t)id, i + 1u };

    api->attach(api, id, slot[i], SHAPE[k].size ? test_lend(api, value,
        SHAPE[k].size) : BRIDGE_ZEROED);
}

/*
** Gives each type, and each 2 types that follow each other, to 3 ids. An
** unload frees the tables from the first type on, and the last one freed is
** the first one used again. So this starts at the last type, and a table gets
** the id that the table of the same types had before.
*/
static void fill(const test_api_t *api, const uint32_t *slot)
{
    uint64_t id;

    for (uint32_t i = SHAPES * EACH; i > 0; i--) {
        id = api->spawn(api);
        attach(api, slot, id, (i - 1u) / EACH);
        attach(api, slot, id, ((i - 1u) / EACH + 1u) % SHAPES);
        id = api->spawn(api);
        attach(api, slot, id, (i - 1u) / EACH);
    }
}

TEST(init)
{
    uint32_t slot[SHAPES];
    bridge_term_t terms[2] = {};

    for (uint32_t i = 0; i < SHAPES; i++) {
        slot[i] = declare(api, i);
        if (shape_of(i) == 0)
            terms[0] = (bridge_term_t){ slot[i], BRIDGE_WRITE, BRIDGE_AND,
                0 };
        if (shape_of(i) == TABLES)
            terms[1] = (bridge_term_t){ slot[i], BRIDGE_WRITE,
                BRIDGE_OPTIONAL, 0 };
    }
    TEST_ADD_SYSTEM(api, "touch", "update", terms, 2, nullptr, 0, nullptr,
        0);
    fill(api, slot);
    return (0);
}

/* Writes no value, but its terms allow it to write 2 types. */
TEST(touch)
{
    (void)api;
    return (0);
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
