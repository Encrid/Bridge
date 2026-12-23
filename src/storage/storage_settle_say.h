/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_SETTLE_SAY_H
    #define BRIDGE_SRC_STORAGE_SETTLE_SAY_H

    #include "bridge_cut.h"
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
    bool tells = !BRIDGE_CUT(columns_unapplied);

    for (uint32_t i = 0; i < 5; i++) {
        if (!m->left[i] | !tells)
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

static inline void say_skipped(bridge_world_t *w, module_t *m)
{
    say_held_t about = { { m, nullptr, BRIDGE_WARN }, &m->gaps[7],
        m->skipped, 0 };

    if (!m->skipped || m == w->writer)
        return;
    say_gapped(w, &about, "module '%s' changes nothing with %u of its "
        "edits: their entity is dead, or a husk that they cannot change",
        m->identity, m->skipped);
    m->skipped = 0;
}

#endif
