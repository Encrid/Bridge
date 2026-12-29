/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_SETTLE_H
    #define BRIDGE_SRC_STORAGE_SETTLE_H

    #include "storage_settle_say.h"

static inline void empty_queues(bridge_world_t *w)
{
    module_t *m = w->work;

    while (m) {
        if (m->queue_len)
            m->changed_now = 1;
        m->queue_len = 0;
        m->list_from = 0;
        m->mark_count = 0;
        if (m->changed_now)
            block_write_room(m);
        m = m->next_work;
    }
}

static inline void settle_all(storage_t *r)
{
    module_t *m;

    if (!BRIDGE_CUT(settle_unsorted))
        block_sort_work(r->w);
    m = r->w->work;
    empty_queues(r->w);
    forget_all(r);
    storage_fold_workers(r->w);
    while (m) {
        say_unapplied(r->w, m);
        say_barred(r->w, m);
        say_unhanded(r->w, m);
        say_skipped(r->w, m);
        m = m->next_work;
    }
}

#endif
