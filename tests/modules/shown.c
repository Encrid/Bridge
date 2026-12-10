/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "shown.h"
#include "offsets_idle.h"

static const char WORD[] = "hi";
static uint64_t g_lone;
static uint32_t g_world;

static void declare_more(uint32_t *s)
{
    s[2] = BRIDGE_COMPONENT("shown:Lit", one_t, BRIDGE_DELETE, BRIDGE_TOGGLE);
    s[3] = BRIDGE_COMPONENT("shown:Near", one_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    s[4] = BRIDGE_COMPONENT("shown:Cell", one_t, BRIDGE_DELETE,
        BRIDGE_DIRECT_INDEXED);
    s[5] = BRIDGE_COMPONENT("shown:World", one_t, BRIDGE_DELETE,
        BRIDGE_SINGLETON);
    s[6] = BRIDGE_COMPONENT("shown:Label", label_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
}

static void fill_first(const uint32_t *s, uint64_t id)
{
    pos_t p = { 1, 2 };
    one_t v[3] = { { 5 }, { 7 }, { 9 } };
    label_t l = { { 0, sizeof(WORD) - 1 } };

    l.text.at = bridge_alloc(l.text.len);
    acc_copy_to_shared(l.text.at, WORD, l.text.len);
    BRIDGE_ATTACH(id, s[0], p);
    bridge_attach(id, s[1], BRIDGE_ZEROED);
    BRIDGE_ATTACH(id, s[2], v[0]);
    BRIDGE_ATTACH(id, s[3], v[1]);
    BRIDGE_ATTACH(id, s[4], v[2]);
    BRIDGE_ATTACH(id, s[6], l);
}

static void fill_rest(const uint32_t *s, uint64_t b, uint64_t c)
{
    pos_t p[2] = { { 3, 4 }, { 5, 6 } };
    one_t v[2] = { { 6 }, { 42 } };

    BRIDGE_ATTACH(b, s[0], p[0]);
    BRIDGE_ATTACH(b, s[2], v[0]);
    BRIDGE_ATTACH(c, s[0], p[1]);
    bridge_attach(c, s[1], BRIDGE_ZEROED);
    BRIDGE_ATTACH(0, s[5], v[1]);
}

BRIDGE_EXPORT(empty) int empty(void)
{
    if (!g_lone)
        return (0);
    bridge_destroy(g_lone);
    bridge_detach(0, g_world);
    g_lone = 0;
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    uint32_t s[7];
    uint64_t first;
    uint64_t second;
    int none = 0;

    s[0] = BRIDGE_COMPONENT("shown:Pos", pos_t, BRIDGE_DELETE, BRIDGE_TABLE);
    s[1] = BRIDGE_DECLARE_TAG("shown:Mark", BRIDGE_DELETE, BRIDGE_TABLE);
    declare_more(s);
    first = bridge_spawn();
    second = bridge_spawn();
    fill_first(s, first);
    fill_rest(s, second, bridge_spawn());
    g_lone = second;
    g_world = s[5];
    BRIDGE_ADD_SYSTEM("empty", "update", &none, 0, &g_world, 1, nullptr, 0);
    return (0);
}
