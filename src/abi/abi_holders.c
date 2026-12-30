/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_entry.h"
#include "bridge_cut.h"

static int refuse_bare(module_t *m)
{
    if (BRIDGE_CUT(holders_bare))
        return (0);
    return (abi_refuse(m, "holders: [budget] references is none"));
}

static int check_room(module_t *m, const bridge_holders_t *h)
{
    if (h->slot >= m->declared_count)
        return (abi_refuse(m, "holders: it names slot %u, which it never "
            "declared", h->slot));
    if (h->out % 8)
        return (abi_refuse(m, "holders: its room is not at a multiple of 8"));
    if (!get_scratch(m, h->out, h->out_len))
        return (abi_refuse(m, "holders: its room lies outside the scratch "
            "arena"));
    return (0);
}

int abi_holders(void *ud, const uint64_t *a, uint64_t *r)
{
    module_t *m = ud;
    const void *at = abi_get_stated(m, a[0], sizeof(bridge_holders_t),
        "holders");
    bridge_holders_t h;
    uint64_t *out;

    r[0] = 0;
    if (!at)
        return (1);
    memcpy(&h, at, sizeof(h));
    if (!m->w->references)
        return (refuse_bare(m));
    if (check_room(m, &h))
        return (1);
    if (m->unseen && !BRIDGE_CUT(holders_unseen))
        return (0);
    out = (uint64_t *)get_scratch(m, h.out, h.out_len);
    r[0] = storage_list_holders(m->w->storage, &(storage_holders_t){
        h.target, abi_rows_of(m->declared[h.slot]), out, h.out_len / 8 });
    return (0);
}
