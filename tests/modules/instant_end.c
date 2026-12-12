/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"

BRIDGE_EXPORT(shutdown) int shutdown(void);

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}

BRIDGE_EXPORT(reload) int reload(void);

BRIDGE_EXPORT(reload) int reload(void)
{
    return (0);
}
