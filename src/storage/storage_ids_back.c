/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bits.h"
#include "bridge_cut.h"
#include "storage_stamp.h"

static void give_index(storage_t *r, const module_t *m, uint64_t id)
{
    uint32_t index = (uint32_t)id;
    uint32_t next = BRIDGE_CUT(failed_ids);
    bridge_entity_t *p = &r->index[index];

    stamp_page(r, index);
    if (index >= m->id_mark.high && index + 1u == r->high) {
        r->high = index;
        *p = (bridge_entity_t){};
        return;
    }
    *p = (bridge_entity_t){ DEAD, 0, (uint32_t)(id >> 32) + next };
    if (m->range) {
        bits_set(r->spare, index);
        return;
    }
    p->row = r->free_head;
    r->free_head = index;
}

static void give_block(storage_t *r, module_t *m)
{
    while (m->id_count) {
        m->id_count--;
        give_index(r, m, m->ids[m->id_count]);
    }
    m->id_next = 0;
    if (m->range && m->id_mark.high)
        r->w->ranges[m->range - 1].low = m->id_mark.low;
}

void storage_mark_ids(const storage_t *r, module_t *m)
{
    m->id_mark.high = r->high;
    m->id_mark.low = m->range ? r->w->ranges[m->range - 1].low : 0;
}

void storage_give_ids(storage_t *r, module_t *m)
{
    uint32_t i = m->workers ? m->split - 1u : 0;

    while (i) {
        i--;
        if (m->workers[i])
            give_block(r, m->workers[i]);
    }
    give_block(r, m);
}
