/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "sliced.h"

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}

/* Writes 64 bytes of the persistent arena, in a variant that is refused. */
void sliced_fill(void)
{
#ifdef SLICED_FILL
    memset(test_get_table()->shared_base + bridge_alloc(64), 0xA5, 64);
#endif
}

BRIDGE_EXPORT(reload) int reload(void)
{
    sliced_fill();
    return (sliced_register(43));
}
