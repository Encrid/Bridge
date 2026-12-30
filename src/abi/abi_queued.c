/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_entry.h"

static_assert((uint32_t)CHANGE_DESTROY == BRIDGE_CHANGE_DESTROY);
static_assert((uint32_t)CHANGE_ATTACH == BRIDGE_CHANGE_ATTACH);
static_assert((uint32_t)CHANGE_DETACH == BRIDGE_CHANGE_DETACH);
static_assert((uint32_t)CHANGE_CLONE == BRIDGE_CHANGE_CLONE);
static_assert((uint32_t)CHANGE_RESIZE == BRIDGE_CHANGE_RESIZE);
static_assert((uint32_t)CHANGE_SEND == BRIDGE_CHANGE_SEND);

static uint32_t find_slot(const module_t *m, const declared_type_t *c)
{
    uint32_t i = 0;

    if (!c)
        return (BRIDGE_NO_SLOT);
    while (m->declared[i] != c)
        i++;
    return (i);
}

static uint32_t copy_change(const module_t *m, uint8_t *out, uint32_t at)
{
    change_t ch;
    bridge_change_t shown = {};
    uint32_t need;

    memcpy(&ch, m->queue + at, sizeof(ch));
    need = BRIDGE_CHANGE_BYTES(ch.size);
    shown.id = ch.id;
    shown.slot = find_slot(m, ch.c);
    shown.kind = (enum bridge_change_kind)ch.op;
    shown.size = ch.size;
    memset(out + at, 0, need);
    memcpy(out + at, &shown, sizeof(shown));
    memcpy(out + at + sizeof(shown), m->queue + at + sizeof(ch), ch.size);
    return (at + need);
}

int abi_queued(void *ud, const uint64_t *a, uint64_t *r)
{
    module_t *m = ud;
    uint8_t *out = (uint8_t *)get_scratch(m, a[0], a[1]);
    uint32_t at = 0;

    r[0] = m->queue_len;
    if (!out)
        return (abi_refuse(m, "queued: its room lies outside the scratch "
            "arena"));
    if (a[0] % 8)
        return (abi_refuse(m, "queued: its room is not at a multiple of 8"));
    if (m->queue_len + BRIDGE_CUT(queued_exact) > a[1])
        return (0);
    while (at < m->queue_len)
        at = copy_change(m, out, at);
    return (0);
}
