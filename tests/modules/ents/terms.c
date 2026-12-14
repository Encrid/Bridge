/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "terms.h"

#if defined(TERMS_SWAP)
constexpr enum terms_type LEAD = SB;
constexpr enum terms_type NEXT = SA;
#else
constexpr enum terms_type LEAD = SA;
constexpr enum terms_type NEXT = SB;
#endif

#if defined(TERMS_PLAYER)
constexpr enum terms_type TARGET = PLAYER;
#else
constexpr enum terms_type TARGET = OTHER;
#endif

uint32_t terms_slot[TYPES];
uint32_t terms_query[3];
uint32_t terms_frame;

static void declare_all(void)
{
    terms_slot[SA] = BRIDGE_COMPONENT("terms:sa_t", count_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    terms_slot[SB] = BRIDGE_COMPONENT("terms:sb_t", count_t, BRIDGE_DELETE,
        BRIDGE_SPARSE_SET);
    terms_slot[ITEM] = BRIDGE_COMPONENT("terms:owned_t", owned_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    terms_slot[PLAYER] = BRIDGE_COMPONENT("terms:player_t", count_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
    terms_slot[OTHER] = BRIDGE_COMPONENT("terms:other_t", count_t,
        BRIDGE_DELETE, BRIDGE_TABLE);
}

static void add_order(void)
{
    bridge_term_t t[2] = {{ terms_slot[PLAYER], BRIDGE_WRITE, BRIDGE_AND, 0 },
        { terms_slot[TARGET], BRIDGE_READ, BRIDGE_TARGET_AND, 0 }};

    (void)BRIDGE_ADD_SYSTEM("grow", "update", nullptr, 0, terms_slot, TYPES,
        nullptr, 0);
    (void)BRIDGE_ADD_SYSTEM("writer", "update", t, 1, nullptr, 0, nullptr,
        0);
    t[0] = (bridge_term_t){ terms_slot[ITEM], BRIDGE_READ, BRIDGE_AND, 0 };
    (void)BRIDGE_ADD_SYSTEM("follower", "update", t, 2, nullptr, 0, nullptr,
        0);
}

static void add_tie(void)
{
    bridge_term_t t[2] = {{ terms_slot[LEAD], BRIDGE_READ, BRIDGE_AND, 0 },
        { terms_slot[NEXT], BRIDGE_READ, BRIDGE_AND, 0 }};

    terms_query[0] = BRIDGE_ADD_SYSTEM("tie", "present", t, 2, nullptr, 0,
        nullptr, 0);
    t[0].slot = terms_slot[SA];
    terms_query[1] = BRIDGE_ADD_SYSTEM("only_a", "present", t, 1, nullptr,
        0, nullptr, 0);
    t[0].slot = terms_slot[SB];
    terms_query[2] = BRIDGE_ADD_SYSTEM("only_b", "present", t, 1, nullptr,
        0, nullptr, 0);
}

BRIDGE_EXPORT(init) int init(void)
{
    terms_frame = 0;
    declare_all();
    add_order();
    add_tie();
    return (0);
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
