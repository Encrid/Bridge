/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "game.h"

#ifdef JOIN_OTHER
    #define JOIN_SET "join:D"
#else
    #define JOIN_SET "join:C"
#endif

BRIDGE_EXPORT(init) int init(void)
{
#ifdef JOIN_SECOND
    (void)BRIDGE_COMPONENT("join:B", marked_t, BRIDGE_STRIP, BRIDGE_TABLE);
#else
    (void)BRIDGE_COMPONENT("join:A", marked_t, BRIDGE_STRIP, BRIDGE_TABLE);
#endif
#ifdef JOIN_MORE
    (void)BRIDGE_COMPONENT(JOIN_SET, marked_t, BRIDGE_STRIP,
        BRIDGE_SPARSE_SET);
#endif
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
