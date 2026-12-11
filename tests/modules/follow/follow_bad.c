/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "follow.h"

static void state(bridge_term_t *t, enum follow_type type, uint8_t oper,
    uint16_t field)
{
    *t = (bridge_term_t){ follow_slot[type], BRIDGE_READ, oper, field };
}

static void observe_one(void)
{
    bridge_term_t t[2];

    state(&t[0], ITEM, BRIDGE_AND, 0);
    state(&t[1], PLAYER, BRIDGE_TARGET_AND, 0);
    (void)BRIDGE_OBSERVER("heard", BRIDGE_ON_ENTER, t, 2, nullptr, 0,
        nullptr, 0);
}

static uint32_t fill(bridge_term_t *t, int bad)
{
    state(&t[0], ITEM, BRIDGE_AND, 0);
    state(&t[1], PLAYER, BRIDGE_TARGET_AND, 0);
    if (bad == 1)
        state(&t[0], PLAYER, BRIDGE_TARGET_AND, 0);
    if (bad == 2)
        t[0].oper = BRIDGE_NOT;
    if (bad == 3)
        t[1].field = 1;
    if (bad == 4)
        state(&t[0], KEEP, BRIDGE_AND, 0);
    if (bad == 5)
        state(&t[2], MARK, BRIDGE_CHANGED, 0);
    if (bad == 7)
        t[0].field = 3;
    return (bad == 5 ? 3 : 2);
}

int follow_bad(int which)
{
    bridge_term_t t[3];
    uint32_t count;

    if (!which)
        return (0);
    if (which == 6) {
        observe_one();
        return (0);
    }
    count = fill(t, which);
    (void)BRIDGE_ADD_SYSTEM("bad", "present", t, count, nullptr, 0,
        nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(bad) int bad(void)
{
    return (0);
}

BRIDGE_EXPORT(heard) int heard(void)
{
    return (0);
}
