/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "ents.h"

#if defined(ENTS_TABLE_ONE)
constexpr enum bridge_storage ONE_STORAGE = BRIDGE_TABLE;
#else
constexpr enum bridge_storage ONE_STORAGE = BRIDGE_SINGLETON;
#endif

#if defined(ENTS_WRITE_OBS)
constexpr uint8_t HEARD_ACCESS = BRIDGE_WRITE;
#else
constexpr uint8_t HEARD_ACCESS = BRIDGE_READ;
#endif

uint32_t ents_slot[TYPES];
uint32_t ents_query[3];

static void declare_all(void)
{
    ents_slot[BODY] = BRIDGE_COMPONENT("ents:hp_t", hp_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    ents_slot[LINK] = BRIDGE_COMPONENT("ents:link_t", link_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    ents_slot[PEER] = BRIDGE_COMPONENT("ents:peer_t", peer_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    ents_slot[GPU] = BRIDGE_DECLARE_AS(BRIDGE_STRUCT, "ents:gpu_t", hp_t,
        BRIDGE_DELETE, BRIDGE_TABLE, BRIDGE_ON_DESTROY_KEEP);
    ents_slot[ONE] = BRIDGE_COMPONENT("ents:one_t", hp_t, BRIDGE_DELETE,
        ONE_STORAGE);
    ents_slot[REFS] = BRIDGE_COMPONENT("ents:refs_t", refs_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
}

static void add_systems(void)
{
    bridge_term_t t = { ents_slot[LINK], BRIDGE_READ, BRIDGE_CHANGED, 0 };

    (void)BRIDGE_ADD_SYSTEM("make", "update", nullptr, 0, ents_slot, TYPES,
        nullptr, 0);
    ents_query[0] = BRIDGE_ADD_SYSTEM("links", "present", &t, 1, nullptr, 0,
        nullptr, 0);
    t.slot = ents_slot[BODY];
    ents_query[1] = BRIDGE_ADD_SYSTEM("bodies", "present", &t, 1, nullptr,
        0, nullptr, 0);
    t = (bridge_term_t){ ents_slot[PEER], BRIDGE_READ, BRIDGE_AND, 0 };
    ents_query[2] = BRIDGE_ADD_SYSTEM("look", "present", &t, 1, nullptr, 0,
        nullptr, 0);
    t = (bridge_term_t){ ents_slot[LINK], HEARD_ACCESS, BRIDGE_AND, 0 };
    (void)BRIDGE_OBSERVER("heard", BRIDGE_ON_ENTER | BRIDGE_ON_ATTACH, &t, 1,
        nullptr, 0, nullptr, 0);
}

BRIDGE_EXPORT(init) int init(void)
{
    ents_frame = 0;
    declare_all();
    add_systems();
    return (0);
}

BRIDGE_EXPORT(reload) int reload(void)
{
    declare_all();
    add_systems();
    return (0);
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
