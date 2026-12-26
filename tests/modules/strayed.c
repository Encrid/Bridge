/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_module.h"
#include "reach.h"
#include "strayed.h"

/*
** Its systems change values with raw memory, with and with no write term: a
** native module can do that past its SDK. The seed is its setting "seed".
*/
static uint32_t slots[STRAYED_TYPES];
static uint32_t text_slot;
static uint32_t none_slot;
static uint64_t ids[STRAYED_ENTITIES];
static uint32_t runs[STRAYED_SYSTEMS];
static uint32_t seed;

static const bridge_entity_t *get_place(const test_api_t *api, uint32_t k)
{
    return (&get_entity_index(api)[(uint32_t)ids[k]]);
}

/* Gives where the value of an entity is, by the layout of its type. */
static uint32_t find_value(const test_api_t *api, uint32_t type, uint32_t k)
{
    const bridge_entity_t *e = get_place(api, k);

    if (type == STRAYED_WORLD)
        return (test_get_cells(api, slots[type]));
    if (type == STRAYED_CELL)
        return (test_get_cells(api, slots[type]) + (uint32_t)ids[k]
            * STRAYED_BYTES);
    if (type == STRAYED_NEAR)
        return (test_get_sparse_index(api, slots[type])[(uint32_t)ids[k]]);
    return (get_column_bases(api)[e->table * test_get_header(api)->types
        + slots[type]] + e->row * STRAYED_BYTES);
}

static void flip(const test_api_t *api, uint32_t k)
{
    const bridge_entity_t *e = get_place(api, k);
    const uint32_t base = get_column_bases(api)[e->table
        * test_get_header(api)->types + slots[STRAYED_BIT]];

    test_get_bits(api, base)[e->row >> 6] ^= 1ull << (e->row & 63);
}

/* Changes a text in its block of the heap. No term of a system names it. */
static void write_text(const test_api_t *api)
{
    const strayed_poke_t p = strayed_poke_text(seed, runs[0]);
    const uint32_t *lists = (const uint32_t *)(api->private_base
        + test_get_header(api)->lists);
    const bridge_list_record_t *l = (const bridge_list_record_t *)
        (api->shared_base + lists[text_slot]);
    const bridge_list_cell_t *cell = (const bridge_list_cell_t *)
        (api->shared_base + l->cells) + (uint32_t)ids[p.entity];

    if (p.made && cell->at)
        api->shared_base[cell->at + p.byte] ^= p.mask;
}

static int run(const test_api_t *api, uint32_t system)
{
    strayed_poke_t p;

    runs[system]++;
    if (!system)
        write_text(api);
    for (uint32_t type = 0; type < STRAYED_TYPES; type++) {
        p = strayed_poke(seed, runs[system], system, type);
        if (!p.made || !strayed_has(p.entity, type))
            continue;
        if (p.flips)
            flip(api, p.entity);
        else
            api->shared_base[find_value(api, type, p.entity) + p.byte]
                ^= p.mask;
    }
    return (0);
}

TEST(sa)
{
    return (run(api, 0));
}

TEST(sb)
{
    return (run(api, 1));
}

TEST(sc)
{
    return (run(api, 2));
}

/* An attach that its system states: the barrier writes, and no system. */
TEST(late)
{
    const strayed_poke_t p = strayed_poke_late(seed, runs[0]);
    uint8_t value[STRAYED_BYTES];

    if (p.made)
        api->shared_base[find_value(api, STRAYED_NEAR, p.entity) + p.byte]
            ^= p.mask;
    memset(value, (int)(runs[0] & 0xff), sizeof(value));
    TEST_ATTACH(api, ids[runs[0] % STRAYED_ENTITIES], slots[STRAYED_ROW],
        value);
    return (0);
}

/*
** Each system runs after the one that is added before it. Its last term is one
** that no entity must have, and none has it.
*/
static uint32_t add_system(const test_api_t *api, uint32_t system,
    uint32_t before)
{
    static const char NAMES[STRAYED_SYSTEMS][3] = { "sa", "sb", "sc" };
    bridge_term_t terms[STRAYED_TYPES + 1];
    uint32_t count = 0;
    uint32_t access;

    for (uint32_t type = 0; type < STRAYED_TYPES; type++) {
        access = strayed_access(seed, system, type);
        if (access != STRAYED_NONE)
            terms[count++] = (bridge_term_t){ slots[type],
                access == STRAYED_WRITES ? BRIDGE_WRITE : BRIDGE_READ,
                type < STRAYED_CELL ? BRIDGE_AND : BRIDGE_OPTIONAL, 0 };
    }
    terms[count++] = (bridge_term_t){ none_slot, BRIDGE_READ, BRIDGE_NOT, 0 };
    return (TEST_ADD_SYSTEM(api, NAMES[system], "update", terms, count,
        nullptr, 0, &before, system ? 1 : 0));
}

/* The host gives each entity a value of both types. */
static uint32_t declare_text(const test_api_t *api, const char *name)
{
    static const char DESC[] = "{ bridge_text_t text; }";

    return (api->declare(api, TEST_STATE(api, bridge_declaration_t,
        test_put(api, name, strlen(name)), (uint32_t)strlen(name),
        BRIDGE_STRUCT, sizeof(bridge_text_t), alignof(bridge_text_t),
        test_put(api, DESC, sizeof(DESC) - 1), sizeof(DESC) - 1,
        BRIDGE_DELETE, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE,
        BRIDGE_ON_CLONE_COPY)));
}

static void declare(const test_api_t *api)
{
    static const struct {
        char name[12];
        enum bridge_storage storage;
    } TYPE[STRAYED_TYPES] = { { "st:Row", BRIDGE_TABLE },
        { "st:Bit", BRIDGE_TOGGLE }, { "st:Near", BRIDGE_SPARSE_SET },
        { "st:Cell", BRIDGE_DIRECT_INDEXED },
        { "st:World", BRIDGE_SINGLETON } };
    static const char DESC[] = "{ uint32_t a; uint32_t b; uint32_t c; }";

    for (uint32_t i = 0; i < STRAYED_TYPES; i++)
        slots[i] = api->declare(api, TEST_STATE(api, bridge_declaration_t,
            test_put(api, TYPE[i].name, strlen(TYPE[i].name)),
            (uint32_t)strlen(TYPE[i].name), BRIDGE_STRUCT, STRAYED_BYTES, 4,
            test_put(api, DESC, sizeof(DESC) - 1), sizeof(DESC) - 1,
            BRIDGE_DELETE, TYPE[i].storage, BRIDGE_ON_DESTROY_REMOVE,
            BRIDGE_ON_CLONE_COPY));
}

TEST(init)
{
    const bridge_given_t *given = (const bridge_given_t *)(api->private_base
        + test_get_header(api)->settings);
    uint32_t before = 0;

    seed = (uint32_t)given->v.i;
    memset(runs, 0, sizeof(runs));
    declare(api);
    text_slot = declare_text(api, "st:Text");
    (void)declare_text(api, "st:Other");
    none_slot = declare_text(api, "st:None");
    for (uint32_t k = 0; k < STRAYED_ENTITIES; k++) {
        ids[k] = api->spawn(api);
        test_log(api, BRIDGE_LOG_INFO, &(bridge_line_t){ "made", 4,
            (uint32_t)ids[k], (uint32_t)(ids[k] >> 32) });
        for (uint32_t i = 0; i < STRAYED_WORLD; i++)
            if (strayed_has(k, i))
                api->attach(api, ids[k], slots[i], BRIDGE_ZEROED);
    }
    api->attach(api, 0, slots[STRAYED_WORLD], BRIDGE_ZEROED);
    for (uint32_t i = 0; i < STRAYED_SYSTEMS; i++)
        before = add_system(api, i, before);
    api->add_system(api, test_put(api, &(bridge_system_statement_t){
        .struct_size = sizeof(bridge_system_statement_t),
        .name = test_put(api, "late", 4), .name_len = 4,
        .phase = test_put(api, "present", 7), .phase_len = 7,
        .changes = test_put(api, &slots[STRAYED_ROW], sizeof(uint32_t)),
        .change_count = 1, .idle = BRIDGE_IDLE_RUN,
        .run = strayed_alone(seed) ? BRIDGE_RUN_EXCLUSIVE
            : BRIDGE_RUN_SHARED }, sizeof(bridge_system_statement_t)));
    return (0);
}

TEST(reload)
{
    (void)api;
    return (1);
}

TEST(shutdown)
{
    (void)api;
    return (0);
}
