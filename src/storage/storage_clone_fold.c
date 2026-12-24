/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_change.h"
#include "storage_clone.h"
#include "storage_husk.h"
#include "storage_runs.h"

static void take_set(storage_t *r, uint64_t from, uint32_t to)
{
    uint64_t *carried = r->scratch;
    uint64_t *work = get_work(r, to);
    uint64_t *attached = get_attached(r, to);
    uint64_t bits;

    get_carried(r, (uint32_t)from, carried);
    for (uint32_t w = 0; w < r->words; w++) {
        bits = carried[w] & ~get_uncopied(r)[w];
        work[w] |= bits;
        if (r->observer_count)
            attached[w] |= bits;
    }
}

void storage_fold_clone(storage_t *r, const uint8_t *pairs, uint32_t count)
{
    uint64_t pair[2];
    bool cut = BRIDGE_CUT(clone_gone);

    for (uint32_t i = 0; i < count; i++) {
        memcpy(pair, pairs + 16u * i, 16);
        if ((!is_alive(r, pair[1])) & !cut)
            continue;
        begin_entity(r, (uint32_t)pair[1]);
        r->folded[(uint32_t)pair[1]] |= CLONED;
        if (is_alive(r, pair[0]))
            take_set(r, pair[0], (uint32_t)pair[1]);
    }
}

static void place_run(storage_t *r, module_t *m, uint32_t at, uint32_t end)
{
    change_t ch;

    while (at < end) {
        memcpy(&ch, m->queue + at, sizeof(ch));
        if (ch.op == CHANGE_CLONE)
            storage_place_group(r, &(clone_group_t){ m,
                m->queue + at + sizeof(ch), ch.size / 16, 0 });
        at += BRIDGE_CHANGE_BYTES(ch.size);
    }
}

void storage_place_clones(storage_t *r)
{
    module_t *m;
    uint32_t at;
    uint32_t end;

    reset_marks(r);
    m = take_next_run(r, &at, &end);
    while (m) {
        place_run(r, m, at, end);
        m = take_next_run(r, &at, &end);
    }
}
