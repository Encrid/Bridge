/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "follow.h"

uint32_t follow_slot[TYPES];
uint32_t follow_query[QUERIES];

#ifndef BAD
    #define BAD 0
#endif

static void declare_all(void)
{
    follow_slot[ITEM] = BRIDGE_COMPONENT("follow:item_t", item_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    follow_slot[LOOT] = BRIDGE_COMPONENT("follow:loot_t", loot_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    follow_slot[KEEP] = BRIDGE_COMPONENT("follow:keep_t", keep_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    follow_slot[PLAYER] = BRIDGE_COMPONENT("follow:player_t", mark_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    follow_slot[MARK] = BRIDGE_COMPONENT("follow:mark_t", mark_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    follow_slot[RICH] = BRIDGE_COMPONENT("follow:rich_t", mark_t,
        BRIDGE_DELETE, BRIDGE_SPARSE_SET);
    follow_slot[BADGE] = BRIDGE_COMPONENT("follow:badge_t", item_t,
        BRIDGE_DELETE, BRIDGE_SPARSE_SET);
    follow_slot[ABSENT] = BRIDGE_COMPONENT("follow:absent_t", mark_t,
        BRIDGE_DELETE, BRIDGE_DIRECT_INDEXED);
    follow_slot[SOLO] = BRIDGE_COMPONENT("follow:solo_t", mark_t,
        BRIDGE_DELETE, BRIDGE_SINGLETON);
}

    #define ADD_TWO(name, holder, target, oper) \
        BRIDGE_ADD_SYSTEM(name, "present", ((bridge_term_t[2]){ \
            { follow_slot[holder], BRIDGE_READ, BRIDGE_AND, 0 }, \
            { follow_slot[target], BRIDGE_READ, oper, 0 }}), 2, nullptr, 0, \
            nullptr, 0)

static void add_three(void)
{
    bridge_term_t t[3] = {{ follow_slot[RICH], BRIDGE_READ, BRIDGE_AND, 0 },
        { follow_slot[BADGE], BRIDGE_READ, BRIDGE_AND, 0 },
        { follow_slot[PLAYER], BRIDGE_READ, BRIDGE_TARGET_AND, 0 }};

    follow_query[PICK] = BRIDGE_ADD_SYSTEM("pick", "present", t, 3,
        nullptr, 0, nullptr, 0);
    t[0].oper = BRIDGE_NOT;
    follow_query[POOR] = BRIDGE_ADD_SYSTEM("poor", "present", t, 3,
        nullptr, 0, nullptr, 0);
    t[0] = (bridge_term_t){ follow_slot[LOOT], BRIDGE_READ, BRIDGE_AND, 0 };
    t[1] = (bridge_term_t){ follow_slot[PLAYER], BRIDGE_READ,
        BRIDGE_TARGET_AND, 1 };
    follow_query[LOOTS] = BRIDGE_ADD_SYSTEM("loots", "present", t, 2,
        nullptr, 0, nullptr, 0);
    t[0] = (bridge_term_t){ follow_slot[ITEM], BRIDGE_READ, BRIDGE_AND, 0 };
    t[1] = (bridge_term_t){ follow_slot[ABSENT], BRIDGE_READ,
        BRIDGE_TARGET_AND, 0 };
    follow_query[SKIP] = BRIDGE_ADD_SYSTEM_AS(BRIDGE_IDLE_SKIP, "skip",
        "present", t, 2, nullptr, 0, nullptr, 0);
    follow_query[BOTH] = BRIDGE_ADD_SYSTEM("both", "present",
        ((bridge_term_t[4]){{ follow_slot[ITEM], BRIDGE_READ, BRIDGE_AND, 0 },
        { follow_slot[PLAYER], BRIDGE_READ, BRIDGE_TARGET_AND, 0 },
        { follow_slot[MARK], BRIDGE_READ, BRIDGE_TARGET_NOT, 0 },
        { follow_slot[BADGE], BRIDGE_READ, BRIDGE_OPTIONAL, 0 }}), 4,
        nullptr, 0, nullptr, 0);
}

static int start(void)
{
    uint32_t changes[7];

    declare_all();
    for (uint32_t k = 0; k < 7; k++)
        changes[k] = follow_slot[k];
    BRIDGE_ADD_SYSTEM("make", "update", nullptr, 0, changes, 7, nullptr, 0);
    follow_query[HAS] = ADD_TWO("has", ITEM, PLAYER, BRIDGE_TARGET_AND);
    follow_query[LACKS] = ADD_TWO("lacks", ITEM, PLAYER, BRIDGE_TARGET_NOT);
    follow_query[RICHES] = ADD_TWO("riches", ITEM, RICH, BRIDGE_TARGET_AND);
    follow_query[BADGES] = ADD_TWO("badges", BADGE, PLAYER,
        BRIDGE_TARGET_AND);
    follow_query[SOLOS] = ADD_TWO("solos", ITEM, SOLO, BRIDGE_TARGET_AND);
    add_three();
    return (follow_bad(BAD));
}

BRIDGE_EXPORT(init) int init(void)
{
    follow_frame = 0;
    return (start());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (start());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
