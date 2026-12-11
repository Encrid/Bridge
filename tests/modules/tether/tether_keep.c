/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"

    #define FREE_FIELDS { bridge_ref_keep_t free; }

BRIDGE_SCHEMA_STRUCT_TYPE(free_t, FREE_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(free_t, FREE_FIELDS);

static uint32_t kept;

BRIDGE_EXPORT(step) int step(void)
{
    uint32_t out = bridge_take_scratch(8);
    uint32_t got;

    got = bridge_holders(BRIDGE_STATE(bridge_holders_t, kept, 1, out, 8));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "holders", got, 0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    int none = 0;

    kept = BRIDGE_COMPONENT("tether:free_t", free_t, BRIDGE_STRIP,
        BRIDGE_TABLE);
    BRIDGE_ADD_SYSTEM("step", "update", &none, 0, nullptr, 0, nullptr, 0);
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
