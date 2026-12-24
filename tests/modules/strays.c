/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_module.h"

#define TRIED(name) (bridge_line_t){ .text = "tried " name, \
    .len = sizeof("tried " name) - 1 }

/*
** Each run gives 1 id that names no live entity to 1 call. The setting
** "twin" is 0 in the module that makes the call. At 1 the module does what
** the contract of a dead id says in place of it: an empty entity for a clone,
** a reference of 0 for a reference that clears, and nothing for the others.
** At 2 the call gets the id of a live entity.
*/
#define ONLY_FIELDS { uint32_t n; }
#define LINK_FIELDS { bridge_ref_clear_t to; }
#define BAG_FIELDS { BRIDGE_LIST(uint32_t, 2) items; }

BRIDGE_SCHEMA_STRUCT_TYPE(only_t, ONLY_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(only_t, ONLY_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(link_t, LINK_FIELDS);
BRIDGE_SCHEMA_STRUCT_TYPE(bag_t, BAG_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(bag_t, BAG_FIELDS);

enum stray_slot : uint32_t {
    ROW,
    NEAR,
    CELL,
    BAG,
    LINK,
    SLOTS
};

enum stray_call : uint32_t {
    DESTROY,
    ATTACH,
    DETACH,
    RESIZE,
    CLONE,
    HOLDERS,
    REFER,
    CALLS
};

constexpr uint32_t STRAYS = 7;
constexpr uint64_t FIRST = 1ull << 32;

typedef struct {
    uint64_t live;
    uint64_t gone;
    uint32_t twin;
    uint32_t seed;
    uint32_t runs;
    uint32_t slot[SLOTS];
} strays_t;
static_assert(sizeof(strays_t) <= 64);

static strays_t *get_own(const test_api_t *api)
{
    return ((strays_t *)(void *)api->own);
}

/* Gives an id with a dead entity, another generation, or a wrong index. */
static uint64_t pick_stray(const test_api_t *api, const strays_t *p)
{
    const uint32_t entities = test_get_header(api)->entities;
    const uint32_t word = (p->seed + p->runs) * 0x9e3779b1u;
    const uint64_t ids[STRAYS] = { p->gone, p->live + FIRST,
        p->live ^ (uint64_t)(word | 1u) << 32, FIRST | (entities - 1u),
        FIRST | entities, UINT64_MAX, FIRST | (entities + word % (1u << 31)) };

    return (p->twin == 2 ? p->live : ids[(p->runs / CALLS) % STRAYS]);
}

/* Tells the host which call follows. */
static void say(const test_api_t *api, const bridge_line_t *line)
{
    test_log(api, BRIDGE_LOG_INFO, line);
}

static void change(const test_api_t *api, const strays_t *p, uint64_t id,
    enum stray_call call)
{
    const uint32_t slot = p->slot[(p->seed + p->runs / CALLS) % BAG];
    only_t only = { p->runs };

    if (call == DESTROY) {
        say(api, &TRIED("destroy"));
        api->destroy(api, id);
    }
    if (call == ATTACH) {
        say(api, &TRIED("attach"));
        TEST_ATTACH(api, id, slot, only);
    }
    if (call == DETACH) {
        say(api, &TRIED("detach"));
        api->detach(api, id, slot);
    }
    if (call == RESIZE) {
        say(api, &TRIED("resize"));
        api->resize(api, TEST_STATE(api, bridge_resize_t, p->slot[BAG], id,
            (uint32_t)offsetof(bag_t, items), 6));
    }
}

/* An id with holders where the contract gives none costs the live entity. */
static void ask(const test_api_t *api, const strays_t *p, uint64_t id,
    enum stray_call call)
{
    uint64_t room[4] = {};
    link_t link = { p->twin == 1 ? 0 : id };
    const uint32_t at = test_put(api, call == CLONE ? &id : room,
        call == CLONE ? sizeof(id) : sizeof(room));

    if (call == CLONE) {
        say(api, &TRIED("clone"));
        (void)api->clone(api, TEST_STATE(api, bridge_clone_t, 1, at,
            test_put(api, room, sizeof(room))));
    }
    if (call == HOLDERS)
        say(api, &TRIED("holders"));
    if (call == HOLDERS && api->holders(api, TEST_STATE(api,
        bridge_holders_t, p->slot[LINK], id, at, sizeof(room))))
        api->destroy(api, p->live);
    if (call == REFER)
        TEST_ATTACH(api, p->live, p->slot[LINK], link);
}

static uint32_t declare(const test_api_t *api, strays_t *p)
{
    p->slot[ROW] = TEST_COMPONENT(api, "strays:Row", only_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    p->slot[NEAR] = TEST_COMPONENT(api, "strays:Near", only_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    p->slot[CELL] = TEST_COMPONENT(api, "strays:Cell", only_t, BRIDGE_DELETE,
        BRIDGE_DIRECT_INDEXED);
    p->slot[BAG] = TEST_COMPONENT(api, "strays:Bag", bag_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    p->slot[LINK] = TEST_COMPONENT(api, "strays:Link", link_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    return (TEST_ADD_SYSTEM(api, "act", "update", nullptr, 0, p->slot, SLOTS,
        nullptr, 0));
}

/* An entity of each storage that holds a reference to itself. */
static uint64_t make(const test_api_t *api, const strays_t *p)
{
    const uint64_t id = api->spawn(api);
    only_t only = { p->runs };
    link_t link = { id };

    for (uint32_t i = 0; i < BAG; i++)
        TEST_ATTACH(api, id, p->slot[i], only);
    api->attach(api, id, p->slot[BAG], BRIDGE_ZEROED);
    TEST_ATTACH(api, id, p->slot[LINK], link);
    return (id);
}

TEST(init)
{
    strays_t *p = get_own(api);
    const bridge_given_t *given = (const bridge_given_t *)
        (api->private_base + test_get_header(api)->settings);

    *p = (strays_t){ .twin = (uint32_t)given[0].v.i,
        .seed = (uint32_t)given[1].v.i };
    (void)declare(api, p);
    p->live = make(api, p);
    p->gone = make(api, p);
    return (0);
}

/* The first run destroys an entity, and each run after it makes 1 call. */
TEST(act)
{
    strays_t *p = get_own(api);
    const enum stray_call call = (enum stray_call)(p->runs % CALLS);
    const uint64_t id = pick_stray(api, p);

    if (p->runs++ == 0) {
        api->destroy(api, p->gone);
        return (0);
    }
    if (p->twin != 1 || call == REFER) {
        change(api, p, id, call);
        ask(api, p, id, call);
    } else if (call == CLONE)
        (void)api->spawn(api);
    return (0);
}

TEST(reload)
{
    (void)api;
    return (1);
}

/* The last call of a module gets an id that no spawn handed out. */
TEST(shutdown)
{
    const strays_t *p = get_own(api);
    only_t only = { p->runs };

    if (!p->twin)
        TEST_ATTACH(api, FIRST | (test_get_header(api)->entities - 1u),
            p->slot[ROW], only);
    return (0);
}
