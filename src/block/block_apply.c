/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "block.h"
#include "bridge_cut.h"

static void note_due(bridge_world_t *w, module_t *m)
{
    bool lacks = m->spawns > 0 && m->id_count < (uint64_t)m->spawns;

    if (m->queue_len || m->id_next || lacks || m->ids_short || m->renewed
        || m->changed_now)
        block_note_work(w, m);
}

void block_note_told(bridge_world_t *w)
{
    module_t *k;
    bool due;

    if (!w->work_told)
        return;
    for (module_t *m = w->modules; m; m = m->next) {
        note_due(w, m);
        due = m->workers && BRIDGE_CUT(slice_takes);
        for (uint32_t i = 0; m->workers && i + 1u < m->split; i++) {
            k = m->workers[i];
            note_due(w, k);
            due |= k->queue_len || k->changed_now;
        }
        if (due && !BRIDGE_CUT(slice_alone))
            block_note_work(w, m);
    }
    w->work_told = false;
}

void block_hand_out(bridge_world_t *w)
{
    module_t *m;
    uint32_t from;

    block_note_told(w);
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
    storage_apply(w->storage, true);
    refill_all(w, hold);
    block_publish_all(w);
    storage_end_publish(w->storage);
    if (w->validate)
        storage_validate_baseline(w->storage);
    w->layout_moved = 0;
}
