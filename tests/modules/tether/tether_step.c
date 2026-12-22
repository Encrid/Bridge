/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "tether.h"

uint64_t tether_ids[NONE];
uint32_t tether_frame;

static uint64_t id_of(enum tether_name at)
{
    return (at == NONE ? 0 : tether_ids[at]);
}

static void link(enum tether_name at, enum tether_name owner,
    enum tether_name parent)
{
    link_t l = { id_of(owner), id_of(parent) };

    BRIDGE_ATTACH(tether_ids[at], tether_link, l);
}

static void many(enum tether_name at, enum tether_name owner,
    enum tether_name parent)
{
    many_t m = {{{ id_of(owner), id_of(parent) },
        { id_of(NONE), id_of(parent) }}, id_of(owner) };

    BRIDGE_ATTACH(tether_ids[at], tether_many, m);
}

static void make_all(void)
{
    mark_t mark = { 7 };

    for (uint32_t i = 0; i < NONE; i++)
        tether_ids[i] = bridge_spawn();
    bridge_destroy(tether_ids[D]);
    link(H1, A, B);
    BRIDGE_ATTACH(tether_ids[H1], tether_mark, mark);
    link(H2, A, NONE);
    BRIDGE_ATTACH(tether_ids[H3], tether_many, ((many_t){{{ id_of(A), 0 },
        { id_of(A), id_of(B) }}, id_of(A) }));
    link(C1, NONE, C0);
    link(C2, NONE, C1);
    link(H4, D, NONE);
    link(H5, NONE, D);
    BRIDGE_ATTACH(0, tether_boss, ((boss_t){ id_of(A) }));
    BRIDGE_ATTACH(tether_ids[T], tether_spot, mark);
    many(H6, H2, NONE);
    link(H7, T, NONE);
    many(H7, H2, NONE);
    link(H8, C0, NONE);
    many(H9, NONE, C0);
    link(E1, E0, NONE);
}

static void act_second(void)
{
    link(H2, A, NONE);
    bridge_destroy(tether_ids[A]);
    bridge_destroy(tether_ids[C0]);
    bridge_detach(tether_ids[H8], tether_link);
    bridge_destroy(tether_ids[E0]);
    bridge_destroy(tether_ids[E1]);
}

#if defined(SELF)
static uint64_t self_ids[2];

static void step_self(void)
{
    uint32_t out = bridge_take_scratch(16);

    if (tether_frame == 1) {
        self_ids[0] = bridge_spawn();
        self_ids[1] = bridge_spawn();
#if defined(SELF_OTHER)
        BRIDGE_ATTACH(self_ids[0], tether_link,
            ((link_t){ self_ids[0], self_ids[1] }));
#else
        BRIDGE_ATTACH(self_ids[0], tether_link,
            ((link_t){ self_ids[0], self_ids[0] }));
#endif
    }
    if (tether_frame == 2)
        bridge_destroy(self_ids[SELF_OTHER + 0]);
    if (tether_frame != 3)
        return;
    BRIDGE_LOG(BRIDGE_LOG_INFO, "self destroyed holders",
        (uint32_t)!bridge_is_alive(self_ids[0])
        + (uint32_t)!bridge_is_alive(self_ids[1]),
        bridge_holders(BRIDGE_STATE(bridge_holders_t, tether_link,
        self_ids[0], out, 16)));
}
#endif

BRIDGE_EXPORT(step) int step(void)
{
    tether_frame++;
#if defined(SELF)
    step_self();
#endif
    if (tether_frame > 1)
        tether_look(tether_frame);
    if (tether_frame == 1)
        make_all();
    if (tether_frame == 2)
        act_second();
    if (tether_frame == 3) {
        link(H4, H2, NONE);
        bridge_destroy(tether_ids[B]);
    }
    return (0);
}
