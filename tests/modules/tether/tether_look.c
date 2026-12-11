/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "tether.h"

uint64_t tether_get(enum tether_name at, uint32_t slot, uint32_t field)
{
    uint64_t e = bridge_get_location(tether_ids[at]);
    uint32_t table = bridge_get_entity_table(e);

    if (!bridge_is_alive(tether_ids[at]) || !bridge_has_column(slot, table))
        return (TETHER_GONE);
    if (slot == tether_mark)
        return (acc_get_32(slot, table, bridge_get_entity_row(e), field));
    return (acc_get_64(slot, table, bridge_get_entity_row(e), field));
}

static void ask(uint32_t tag, uint64_t target, uint32_t slot,
    uint32_t room)
{
    uint32_t out = bridge_take_scratch(16);
    uint32_t got;

    acc_set_own_32(out, 99);
#if defined(BAD) && BAD == 1
    slot = 9;
#elif defined(BAD) && BAD == 2
    out += 4;
#elif defined(BAD) && BAD == 3
    room = 1u << 30;
#endif
#if defined(BAD) && BAD == 4
    (void)target;
    (void)slot;
    got = bridge_holders(out);
#else
    got = bridge_holders(BRIDGE_STATE(bridge_holders_t, slot,
        target, out, room));
#endif
    BRIDGE_LOG(BRIDGE_LOG_INFO, "holders", tag * 10 + got,
        (uint32_t)acc_get_own_64(out));
    if (got == 2 && room == 16)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "second", tag,
            (uint32_t)acc_get_own_64(out + 8));
}

static void say_second(void)
{
    ask(1, tether_ids[A], tether_link, 16);
    ask(2, tether_ids[A], tether_link, 8);
    ask(3, tether_ids[A], tether_many, 16);
    ask(4, tether_ids[B], tether_link, 16);
    ask(5, tether_ids[B], tether_many, 16);
    ask(6, tether_ids[C0], tether_link, 16);
    ask(9, tether_ids[A], tether_boss, 16);
    ask(11, UINT32_MAX, tether_link, 16);
    ask(12, tether_ids[A] + (1ull << 32), tether_link, 16);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "h4 owner h5 alive",
        (uint32_t)tether_get(H4, tether_link, 0),
        (uint32_t)bridge_is_alive(tether_ids[H5]));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "write link mark",
        acc_get_own_32(BRIDGE_HEADER(write) + 4 * tether_link),
        acc_get_own_32(BRIDGE_HEADER(write) + 4 * tether_mark));
}

static void say_third(void)
{
    ask(7, tether_ids[A], tether_link, 16);
    ask(10, tether_ids[A], tether_boss, 16);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "h1 h2 owner",
        (uint32_t)tether_get(H1, tether_link, 0),
        (uint32_t)tether_get(H2, tether_link, 0));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "h3 owners",
        (uint32_t)tether_get(H3, tether_many, 0),
        (uint32_t)tether_get(H3, tether_many, 16));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "h3 free kept",
        tether_get(H3, tether_many, 32) == tether_ids[A], 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "h9 alive h8 link",
        (uint32_t)bridge_is_alive(tether_ids[H9]),
        tether_get(H8, tether_link, 0) == TETHER_GONE);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "c1 c2 alive",
        (uint32_t)bridge_is_alive(tether_ids[C1]),
        (uint32_t)bridge_is_alive(tether_ids[C2]));
}

void tether_look(uint32_t frame)
{
    if (frame == 2)
        say_second();
    if (frame == 3)
        say_third();
    if (frame != 4)
        return;
    ask(8, tether_ids[B], tether_link, 16);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "h1 mark link",
        (uint32_t)tether_get(H1, tether_mark, 0),
        tether_get(H1, tether_link, 0) == TETHER_GONE);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "h3 alive", 0,
        (uint32_t)bridge_is_alive(tether_ids[H3]));
}
