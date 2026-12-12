/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"

uint32_t trespass_find_misplaced(void);

uint32_t trespass_find_misplaced(void)
{
    uint32_t types = BRIDGE_HEADER(types);
    uint32_t ends[9] = { BRIDGE_HEADER(queries) + 8u,
        BRIDGE_HEADER(observers) + 8u,
        BRIDGE_HEADER(column_base) + 4u * types * BRIDGE_HEADER(tables),
        BRIDGE_HEADER(kept) + 4u * types, BRIDGE_HEADER(stride) + 4u * types,
        BRIDGE_HEADER(write) + 4u * types, BRIDGE_HEADER(kind) + 4u * types,
        BRIDGE_HEADER(lists) + 4u * types,
        BRIDGE_HEADER(owned) + 4u + 8u * BRIDGE_OWNED_CAP };
    uint32_t starts[9] = { BRIDGE_HEADER(observers),
        BRIDGE_HEADER(column_base), BRIDGE_HEADER(kept),
        BRIDGE_HEADER(stride), BRIDGE_HEADER(write), BRIDGE_HEADER(kind),
        BRIDGE_HEADER(lists), BRIDGE_HEADER(owned), BRIDGE_HEADER(access) };

    for (uint32_t i = 0; i < 9; i++)
        if (ends[i] != starts[i])
            return (i + 1);
    return (0);
}
