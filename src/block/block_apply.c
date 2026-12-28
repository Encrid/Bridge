/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "block.h"
#include "bridge_cut.h"

static bool note_due(bridge_world_t *w, module_t *m)
{
    bool lacks = m->spawns > 0 && m->id_count < (uint64_t)m->spawns;

    if (m->queue_len || m->id_next || lacks || m->ids_short || m->renewed
        || m->changed_now)
        block_note_work(w, m);
    return (m->working);
}

static void note_told(bridge_world_t *w)
{
    bool due;

    for (module_t *m = w->modules; m; m = m->next) {
        due = note_due(w, m);
        for (uint32_t i = 0; m->workers && i + 1u < m->split; i++)
            due |= note_due(w, m->workers[i]);
        if (due)
            block_note_work(w, m);
    }
    w->work_told = false;
}

void block_hand_out(bridge_world_t *w)
{
    module_t *m;
    uint32_t from;

    if (w->work_told)
        note_told(w);
    m = w->work;
    while (m) {
        storage_hand_out(w->storage, m->ids, m->id_next);
        from = m->lent * !BRIDGE_CUT(lent_early);
        if (m->lender)
            storage_hand_out(w->storage, m->lender->ids + from,
                m->lender->id_next - from);
        m = m->next_work;
    }
}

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
    block_hand_out(w);
    storage_apply(w->storage);
    refill_all(w, hold);
    block_publish_all(w);
    storage_end_publish(w->storage);
    if (w->validate)
        storage_validate_baseline(w->storage);
    w->layout_moved = 0;
}
