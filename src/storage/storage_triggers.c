/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "storage_publish.h"

static uint64_t put_trigger(publish_t *p, const bridge_system_t *sys,
    uint32_t k, uint64_t rec)
{
    uint32_t size = sys->removed_size;
    bool other = BRIDGE_CUT(trigger_fields);
    bridge_trigger_t t = { sys->pending[k - (other & (k != 0))].id,
        sys->pending[k].events, 0 };
    bool kept = size && t.events & BRIDGE_ON_LEAVE;

    if (kept) {
        memcpy(p->m->priv + rec, sys->removed + (size_t)k * size, size);
        t.removed = (uint32_t)rec;
    }
    memcpy(p->m->priv + p->at + (uint64_t)k * sizeof(t), &t, sizeof(t));
    return (rec + (kept ? size : 0));
}

int storage_write_triggers(publish_t *p, uint32_t q)
{
    module_t *m = p->m;
    const bridge_system_t *sys = m->observers[q];
    uint32_t queries = (uint32_t)sizeof(bridge_query_t) * m->system_count;
    bridge_list_t *slot = (bridge_list_t *)(m->priv + m->spans + queries) + q;
    uint64_t rec = p->at + (uint64_t)sys->pending_count
        * sizeof(bridge_trigger_t);

    if (rec + (uint64_t)sys->pending_count * sys->removed_size > p->end)
        return (1);
    slot->count = sys->pending_count;
    slot->at = (uint32_t)p->at;
    for (uint32_t k = 0; k < sys->pending_count; k++)
        rec = put_trigger(p, sys, k, rec);
    p->at = rec;
    return (0);
}
