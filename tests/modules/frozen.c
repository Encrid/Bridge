/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_schema.h"
#include "test_offsets.h"

#if defined(FROZEN_TURNED)
    #define VEC2_FIELDS { float y; float x; }
#else
    #define VEC2_FIELDS { float x; float y; }
#endif

BRIDGE_SCHEMA_STRUCT_TYPE(vec2_t, VEC2_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(vec2_t, VEC2_FIELDS);

static int declare(void)
{
    (void)BRIDGE_DECLARE(BRIDGE_STRUCT, "save:vec2_t", vec2_t, BRIDGE_DELETE,
        BRIDGE_TABLE);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    return (declare());
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (declare());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}
