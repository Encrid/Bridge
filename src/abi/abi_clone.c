/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_entry.h"

static void put_sources(const uint8_t *ids, uint32_t count, uint8_t *pairs)
{
    for (uint32_t i = 0; i < count; i++)
        memcpy(pairs + 16u * i, ids + 8u * i, 8);
}

static void hand_out(module_t *m, const bridge_clone_t *c, uint8_t *pairs)
{
    module_t *from = m->lender ? m->lender : m;
    const uint8_t *ids = get_scratch(m, c->from, 8ull * c->count);
    uint8_t *out = m->priv + c->out;
    bool cut = BRIDGE_CUT(abi_clone_in_turn);
    uint64_t made;

    put_sources(ids, c->count, pairs);
    for (uint32_t i = 0; i < c->count; i++) {
        made = from->ids[from->id_next];
        from->id_next++;
        memcpy(pairs + 16u * i, ids + 8u * i, 8u * cut);
        memcpy(pairs + 16u * i + 8u, &made, 8);
        memcpy(out + 8u * i, &made, 8);
    }
}

int abi_clone(void *ud, const uint64_t *a, uint64_t *r)
{
    module_t *m = ud;
    const void *at = abi_get_stated(m, a[0], sizeof(bridge_clone_t),
        "clone");
    bridge_clone_t c;
    change_t ch = { 0, nullptr, 0, CHANGE_CLONE };

    r[0] = 0;
    if (!at)
        return (1);
    memcpy(&c, at, sizeof(c));
    if (abi_check_clone(m, &c))
        return (1);
    ch.size = 16u * c.count;
    if (queue_change(m, &ch, nullptr))
        return (1);
    hand_out(m, &c, m->queue + m->queue_len - BRIDGE_CHANGE_BYTES(ch.size)
        + sizeof(ch));
    r[0] = c.count;
    return (0);
}
