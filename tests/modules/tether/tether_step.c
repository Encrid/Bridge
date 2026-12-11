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

BRIDGE_EXPORT(step) int step(void)
{
    tether_frame++;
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
