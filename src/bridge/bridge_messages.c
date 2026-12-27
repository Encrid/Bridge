/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"

int bridge_read_messages(bridge_world_t *w, uint32_t type, void *out,
    uint32_t len)
{
    const declared_type_t *c;
    int result = -1;

    if (!bridge_own(w))
        return (-1);
    c = type < w->listed_count ? w->listed[type] : nullptr;
    if (c && c->storage == BRIDGE_MESSAGE)
        result = storage_read_messages(w->storage, c->type, out, len);
    bridge_leave(w, true);
    return (result);
}
