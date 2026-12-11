/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "follow.h"

BRIDGE_EXPORT(badges) int badges(void)
{
    follow_say(BADGES);
    return (0);
}

BRIDGE_EXPORT(pick) int pick(void)
{
    follow_say(PICK);
    return (0);
}

BRIDGE_EXPORT(poor) int poor(void)
{
    follow_say(POOR);
    return (0);
}

BRIDGE_EXPORT(loots) int loots(void)
{
    follow_say(LOOTS);
    return (0);
}

BRIDGE_EXPORT(both) int both(void)
{
    follow_say(BOTH);
    return (0);
}

BRIDGE_EXPORT(solos) int solos(void)
{
    follow_say(SOLOS);
    return (0);
}
