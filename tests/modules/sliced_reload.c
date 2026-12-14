/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "sliced.h"

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}

void sliced_find(void)
{
    static const char NAME[] = "shown:Pos";
    uint32_t slot = bridge_find(BRIDGE_STATE(bridge_lookup_t,
        bridge_put(NAME, sizeof(NAME) - 1), sizeof(NAME) - 1, 0, 0, 0));

    BRIDGE_LOG(BRIDGE_LOG_INFO, "found", slot, 0);
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (sliced_register(43));
}
