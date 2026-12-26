/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "game.h"
#include "offsets_idle.h"

BRIDGE_EXPORT(stop) int stop(void)
{
    return (STOP_STATUS);
}

BRIDGE_EXPORT(init) int init(void)
{
    int none = 0;

    BRIDGE_ADD_SYSTEM("stop", "update", &none, 0, nullptr, 0, nullptr, 0);
    return (INIT_STATUS);
}

