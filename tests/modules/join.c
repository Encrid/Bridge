/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "game.h"

    #define JOIN_SET "join:C"

BRIDGE_EXPORT(init) int init(void)
{
    (void)BRIDGE_COMPONENT("join:A", marked_t, BRIDGE_STRIP, BRIDGE_TABLE);
    return (0);
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (init());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
