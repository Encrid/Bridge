/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_list.h"

void storage_drop_messages(storage_t *r, const storage_type_t *type)
{
    bridge_world_t *w = r->w;
    uint32_t gone = UINT32_MAX;
    uint32_t pair[2];
    uint32_t at = 0;

    while (at < w->message_used) {
        memcpy(pair, w->messages + at, sizeof(pair));
        if (pair[0] == type->id && !BRIDGE_CUT(posts_kept))
            memcpy(w->messages + at, &gone, sizeof(gone));
        at += MESSAGE_HEAD + ((pair[1] + 7u) & ~7u);
    }
}
