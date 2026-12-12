/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"
#include "offsets_idle.h"

#define ONE_FIELDS { int32_t v; }

BRIDGE_SCHEMA_STRUCT_TYPE(one_t, ONE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(one_t, ONE_FIELDS);

static void declare_all(uint32_t *s)
{
    s[0] = BRIDGE_COMPONENT("match:Pos", one_t, BRIDGE_DELETE, BRIDGE_TABLE);
    s[1] = BRIDGE_DECLARE_TAG("match:Mark", BRIDGE_DELETE, BRIDGE_TABLE);
    s[2] = BRIDGE_COMPONENT("match:Lit", one_t, BRIDGE_DELETE,
        BRIDGE_TOGGLE);
    s[3] = BRIDGE_COMPONENT("match:Near", one_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    s[4] = BRIDGE_COMPONENT("match:Far", one_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    s[5] = BRIDGE_COMPONENT("match:Void", one_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    s[6] = BRIDGE_COMPONENT("match:Cell", one_t, BRIDGE_DELETE,
        BRIDGE_DIRECT_INDEXED);
    s[7] = BRIDGE_COMPONENT("match:World", one_t, BRIDGE_DELETE,
        BRIDGE_SINGLETON);
}

static void give(uint64_t id, uint32_t slot)
{
    bridge_attach(id, slot, BRIDGE_ZEROED);
}

BRIDGE_EXPORT(init) int init(void)
{
    uint32_t s[8];
    uint64_t e[5];

    declare_all(s);
    for (int i = 0; i < 5; i++)
        e[i] = bridge_spawn();
    give(e[0], s[0]);
    give(e[0], s[1]);
    give(e[0], s[2]);
    give(e[0], s[3]);
    give(e[0], s[4]);
    give(e[1], s[0]);
    give(e[1], s[2]);
    give(e[1], s[3]);
    give(e[2], s[0]);
    give(e[2], s[1]);
    give(e[3], s[3]);
    give(e[4], s[0]);
    give(0, s[7]);
    return (0);
}
