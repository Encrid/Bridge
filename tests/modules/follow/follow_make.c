/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "follow.h"

uint64_t follow_ids[NAMES];
uint32_t follow_frame;

static void own(enum follow_name at, enum follow_type type, uint64_t owner)
{
    item_t item = { owner };

    BRIDGE_ATTACH(follow_ids[at], follow_slot[type], item);
}

static void mark(enum follow_name at, enum follow_type type)
{
    mark_t m = { 1 };

    BRIDGE_ATTACH(follow_ids[at], follow_slot[type], m);
}

static void make_all(void)
{
    loot_t loot;

    for (uint32_t i = 0; i < NAMES; i++)
        follow_ids[i] = bridge_spawn();
    mark(P1, PLAYER);
    mark(P2, PLAYER);
    mark(P2, MARK);
    mark(P2, RICH);
    mark(P3, PLAYER);
    mark(N2, MARK);
#ifdef MARKED
    mark(P1, MARK);
#endif
    own(I1, ITEM, follow_ids[P1]);
    own(I2, ITEM, follow_ids[P2]);
    own(I3, ITEM, follow_ids[N1]);
    own(I4, ITEM, follow_ids[N2]);
    own(I5, ITEM, 0);
    own(I6, ITEM, follow_ids[P3]);
    own(B1, BADGE, follow_ids[P1]);
    mark(B1, RICH);
    own(B2, BADGE, follow_ids[N2]);
    loot = (loot_t){ follow_ids[BOX], follow_ids[P2] };
    BRIDGE_ATTACH(follow_ids[L1], follow_slot[LOOT], loot);
}

BRIDGE_EXPORT(make) int make(void)
{
    follow_frame++;
    if (follow_frame == 1)
        make_all();
    if (follow_frame == 2) {
        bridge_destroy(follow_ids[P3]);
        bridge_detach(follow_ids[P1], follow_slot[PLAYER]);
        mark(N2, PLAYER);
    }
    return (0);
}
