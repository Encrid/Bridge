/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "block.h"

static void refill_all(bridge_world_t *w, bool hold)
{
    module_t *m = w->work;

    while (m) {
        if (hold)
            abi_hold_asked(m);
        block_refill(w, m);
        m = m->next_work;
    }
}

void block_apply(bridge_world_t *w, bool hold)
{
    block_sort_work(w);
    block_hand_out(w);
    storage_apply(w->storage);
    refill_all(w, hold);
    block_publish_all(w);
    storage_end_publish(w->storage);
    if (w->validate)
        storage_validate_baseline(w->storage);
    w->layout_moved = 0;
}
