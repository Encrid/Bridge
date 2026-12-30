/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "block.h"
#include "bridge_cut.h"
#include "bridge_ticks.h"

static void stop_full(bridge_world_t *w, module_t *m, const char *list)
{
    const say_t about = { m, nullptr, BRIDGE_ERR };

    m->stopped = 1;
    if (list) {
        say_about(w, &about, "module '%s' is stopped: the list of its "
            "system or observer '%s' no longer fits in its spans of %u bytes",
            m->identity, list, m->spans_len);
    } else {
        say_about(w, &about, "module '%s' is stopped: what its queries "
            "match no longer fits in its spans of %u bytes", m->identity,
            m->spans_len);
    }
    if (m->on_error == BRIDGE_FAIL)
        bridge_stop(w, m->identity, "was stopped");
}

static bool is_read(const module_t *m)
{
    bool called = m->running && !BRIDGE_CUT(now_unread);

    return (!m->main && (!m->stopped || called));
}

void block_publish_all(bridge_world_t *w)
{
    bool all = w->layout_moved || storage_is_reshaped(w->storage);
    module_t *m;
    const char *list;

    m = all ? w->modules : w->work;
    while (m) {
        list = nullptr;
        if (is_read(m) && storage_publish(w->storage, m, &list)
            && !m->stopped)
            stop_full(w, m, list);
        m->published += (!m->main | BRIDGE_CUT(publish_worker))
            * BRIDGE_PUBLISHES();
        m = all ? m->next : m->next_work;
    }
}

void block_show_last(bridge_world_t *w, module_t *m)
{
    const say_t about = { m, nullptr, BRIDGE_WARN };
    const char *list;

    if (!m->unseen)
        w->layout_moved = 1 + (BRIDGE_CUT(shutdown_columns)
            || BRIDGE_CUT(shutdown_query));
    if (storage_publish(w->storage, m, &list))
        say_about(w, &about, "module '%s': its spans of %u bytes have no room "
            "for all that its shutdown can read, so what has no room is empty",
            m->identity, m->spans_len);
    if (!m->unseen)
        storage_end_publish(w->storage);
}
