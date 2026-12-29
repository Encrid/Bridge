/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_image.h"
#include "storage_page.h"

void storage_note_ids(module_t *m, uint32_t tick, uint32_t added)
{
    ids_log_t *l = &m->ids_log;

    if (!added && BRIDGE_CUT(ids_idle))
        l->tick = tick;
    if (!added)
        return;
    l->ticks[l->count % IDS_LOG] = tick;
    l->from[l->count % IDS_LOG] = l->added;
    l->count++;
    l->added += added;
}

uint32_t storage_ids_tail(const module_t *m, uint32_t since)
{
    const ids_log_t *l = &m->ids_log;
    uint32_t n = l->count < IDS_LOG ? (uint32_t)l->count : IDS_LOG;
    uint32_t from = l->added;
    uint32_t k = 0;
    uint32_t at;

    if (is_since(l->tick, since))
        return (m->id_count);
    while (k < n) {
        at = (uint32_t)((l->count - 1u - k) % IDS_LOG);
        if (!is_since(l->ticks[at], since))
            break;
        from = l->from[at];
        k++;
    }
    if (k == IDS_LOG)
        return (m->id_count);
    return (l->added - from < m->id_count ? l->added - from : m->id_count);
}
