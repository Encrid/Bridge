/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_SETTLE_H
    #define BRIDGE_SRC_STORAGE_SETTLE_H

    #include "storage_forget.h"
    #include "storage_workers.h"

static inline void say_unapplied(bridge_world_t *w, module_t *m)
{
    say_held_t about = { { m, nullptr, BRIDGE_ERR }, nullptr, 0, 0 };
    const char *what[5] = { "tables", "columns", "references", "heap",
        "messages" };
    const char *unit[5] = { "", " bytes", "", " bytes", " bytes" };
    uint32_t most[5] = { w->tables, w->columns_len, w->references,
        w->heap_len, w->messages_len };

    for (uint32_t i = 0; i < 5; i++) {
        if (!m->left[i])
            continue;
        about.gap = &m->gaps[i];
        about.amount = m->left[i];
        say_gapped(w, &about, "module '%s': [budget] %s of "
            "%u%s is used up. Not applied, of the changes it asked: %u",
            m->identity, what[i], most[i], unit[i], m->left[i]);
        m->fault_now = "by entities it changed that could not be placed";
    }
    memset(m->left, 0, sizeof(m->left));
}

static inline void say_barred(bridge_world_t *w, module_t *m)
{
    say_held_t about = { { m, nullptr, BRIDGE_ERR }, &m->gaps[5],
        m->barred, 0 };

    if (!m->barred)
        return;
    say_gapped(w, &about, "module '%s' asked to destroy "
        "entities that carry nothing it may write. Left as they were: %u",
        m->identity, m->barred);
    m->barred = 0;
    m->fault_now = "by destroys of entities that carry nothing it may "
        "write";
}

static inline void say_unhanded(bridge_world_t *w, module_t *m)
{
    say_held_t about = { { m, nullptr, BRIDGE_ERR }, &m->gaps[6],
        m->unhanded, 0 };

    if (!m->unhanded)
        return;
    say_gapped(w, &about, "module '%s' asked to attach or "
        "detach a component of an id that spawn never handed it. Left "
        "undone: %u", m->identity, m->unhanded);
    m->unhanded = 0;
    m->fault_now = "by attaches or detaches of an id that spawn never handed "
        "it";
}

static inline void empty_queues(bridge_world_t *w)
{
    module_t *m = w->work;

    while (m) {
        if (m->queue_len)
            m->changed_now = 1;
        m->queue_len = 0;
        m->mark_count = 0;
        if (m->changed_now)
            block_write_room(m);
        m = m->next_work;
    }
}

static inline void settle_all(storage_t *r)
{
    module_t *m;

    block_sort_work(r->w);
    m = r->w->work;
    empty_queues(r->w);
    forget_all(r);
    storage_fold_workers(r->w);
    while (m) {
        say_unapplied(r->w, m);
        say_barred(r->w, m);
        say_unhanded(r->w, m);
        m = m->next_work;
    }
}

#endif
