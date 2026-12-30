/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "block.h"
#include "bridge_cut.h"

void block_note_work(bridge_world_t *w, module_t *m)
{
    if (m->working || !m->linked)
        return;
    m->working = true;
    m->next_work = w->work;
    w->work = m;
    w->work_mixed = true;
}

void block_keep_work(bridge_world_t *w)
{
    module_t **at = &w->work;
    module_t *m;
    bool told;
    bool held;

    while (*at) {
        m = *at;
        told = m->had_triggers && (!m->stopped | BRIDGE_CUT(stopped_work));
        held = m->id_next && !BRIDGE_CUT(held_work);
        if (m->queue_len || told || held || m->ids_short || m->renewed) {
            at = &m->next_work;
            continue;
        }
        *at = m->next_work;
        m->working = false;
    }
}

void block_drop_work(bridge_world_t *w, const module_t *m)
{
    module_t **at = &w->work;

    if (!m->working)
        return;
    while (*at != m)
        at = &(*at)->next_work;
    *at = m->next_work;
}

void block_join_work(bridge_world_t *w, module_t *m)
{
    m->place = w->places++ << 8;
    m->linked = true;
    block_note_work(w, m);
    for (uint32_t i = 0; m->workers && i + 1u < m->split; i++) {
        m->workers[i]->place = m->place + (BRIDGE_CUT(slices_turned)
            ? m->split - 1u - i : i + 1u);
        m->workers[i]->linked = true;
    }
}

void block_take_place(bridge_world_t *w, module_t *n, const module_t *old)
{
    module_t **link = &w->modules;

    while (*link != old)
        link = &(*link)->next;
    n->next = old->next;
    *link = n;
    n->place = old->place;
    n->linked = true;
    block_note_work(w, n);
    for (uint32_t i = 0; n->workers && i + 1u < n->split; i++) {
        n->workers[i]->place = n->place + (BRIDGE_CUT(slices_turned)
            ? n->split - 1u - i : i + 1u);
        n->workers[i]->linked = true;
        if (!BRIDGE_CUT(worker_short))
            block_note_work(w, n->workers[i]);
    }
}
