/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_inside.h"

static uint64_t count_staged(const declared_type_t *c, const uint8_t *value)
{
    uint64_t end = c->size;
    bridge_items_t head;
    uint64_t last;

    for (uint32_t k = 0; k < c->list_count; k++) {
        memcpy(&head, value + c->lists[k].at, sizeof(head));
        last = head.at + (uint64_t)head.count * c->lists[k].item;
        if (head.at && last > end)
            end = last;
    }
    return (end);
}

static void move_heads(const module_t *m, const declared_type_t *c)
{
    uint8_t *staged = m->priv + m->scratch;
    bridge_items_t head;

    for (uint32_t k = 0; k < c->list_count; k++) {
        memcpy(&head, staged + c->lists[k].at, sizeof(head));
        if (head.at)
            head.at += m->scratch;
        memcpy(staged + c->lists[k].at, &head, sizeof(head));
    }
}

int bridge_stage_value(module_t *m, const declared_type_t *c,
    const uint8_t *value)
{
    uint64_t len = count_staged(c, value);

    if (len > m->scratch_len)
        return (abi_refuse(m, "the value of '%s' does not fit in its scratch "
            "arena", c->name));
    memcpy(m->priv + m->scratch, value, (size_t)len);
    move_heads(m, c);
    return (0);
}

int bridge_send_edit(module_t *m, const bridge_edit_t *e, uint64_t slot)
{
    uint64_t a[2] = { slot, BRIDGE_ZEROED };
    uint64_t r[1] = {};

    if (e->id)
        return (abi_refuse(m, "send: a message is on no entity, and its id "
            "is 0"));
    if (e->value && bridge_stage_value(m, m->declared[slot], e->value))
        return (1);
    if (e->value)
        a[1] = m->scratch;
    return (abi_send(m, a, r));
}
