/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "terms.h"

BRIDGE_EXPORT(reload) int reload(void)
{
    return (init());
}

BRIDGE_EXPORT(writer) int writer(void)
{
    return (0);
}

BRIDGE_EXPORT(follower) int follower(void)
{
    return (0);
}
