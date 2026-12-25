/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi.h"
#include "block.h"
#include "schedule.h"

int abi_apply_now(module_t *m, int refused)
{
    const bridge_system_t *run = m->running;
    bridge_header_t *h = (bridge_header_t *)m->priv;

    if (refused || !run || !run->exclusive)
        return (refused);
    if (m->w->validate)
        schedule_validate_system(m->systems[run->slot]);
    m->systems[run->slot]->applied = true;
    block_note_work(m->w, m);
    block_apply(m->w, false);
    if (run->filters)
        storage_filter_spans(m->w->storage, run);
    h->access = m->access_at + run->slot * m->declared_count;
    return (0);
}

int abi_destroy_now(void *ud, const uint64_t *a, uint64_t *r)
{
    return (abi_apply_now(ud, abi_destroy(ud, a, r)));
}

int abi_attach_now(void *ud, const uint64_t *a, uint64_t *r)
{
    return (abi_apply_now(ud, abi_attach(ud, a, r)));
}

int abi_detach_now(void *ud, const uint64_t *a, uint64_t *r)
{
    return (abi_apply_now(ud, abi_detach(ud, a, r)));
}
