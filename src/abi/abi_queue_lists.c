/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_entry.h"
#include "bridge_cut.h"

static bridge_items_t read_items(const uint8_t *value, const storage_list_t *l)
{
    bridge_items_t head;

    memcpy(&head, value + l->at, sizeof(head));
    return (head);
}

static int check_list(module_t *m, const declared_type_t *c,
    const uint8_t *value, const storage_list_t *l)
{
    bridge_items_t head = read_items(value, l);

    if (!head.at && head.count > l->room)
        return (abi_refuse(m, "attach: the list at byte %u of '%s' counts %u "
            "items, and its room in the row holds %u", l->at, c->name,
            head.count, l->room));
    if (head.at && !get_scratch(m, head.at, (uint64_t)head.count * l->item))
        return (abi_refuse(m, "attach: the items of the list at byte %u of "
            "'%s' lie outside the scratch arena", l->at, c->name));
    return (0);
}

static uint64_t count_bytes(const declared_type_t *c, const uint8_t *value)
{
    uint64_t total = (c->size + 7u) & ~7u;
    bridge_items_t head;

    for (uint32_t k = 0; k < c->list_count; k++) {
        head = read_items(value, &c->lists[k]);
        if (head.at)
            total += ((uint64_t)head.count * c->lists[k].item + 7u) & ~7ull;
    }
    return (total);
}

static void put_items(const module_t *m, const declared_type_t *c,
    const uint8_t *value, uint8_t *out)
{
    uint32_t at = (c->size + 7u) & ~7u;
    bridge_items_t head;
    uint32_t bytes;

    memcpy(out, value, c->size);
    for (uint32_t k = 0; k < c->list_count; k++) {
        head = read_items(value, &c->lists[k]);
        if (!head.at)
            continue;
        bytes = head.count * c->lists[k].item;
        memcpy(out + at, m->priv + head.at, bytes);
        head.at = at;
        memcpy(out + c->lists[k].at, &head, sizeof(head));
        at += (bytes + 7u) & ~7u;
    }
}

int abi_queue_lists(module_t *m, change_t *ch, const uint8_t *value)
{
    const declared_type_t *c = ch->c;
    uint32_t at = m->queue_len;
    uint64_t total = count_bytes(c, value);

    for (uint32_t k = 0; k < c->list_count; k++) {
        if (check_list(m, c, value, &c->lists[k]))
            return (1);
    }
    ch->size = (uint32_t)total;
    if (total > m->queue_room)
        ch->size = m->queue_room + 8;
    if (queue_change(m, ch, nullptr))
        return (1);
    memset(m->queue + at + sizeof(*ch), 0,
        (size_t)ch->size * !BRIDGE_CUT(queue_gaps));
    put_items(m, c, value, m->queue + at + sizeof(*ch));
    return (0);
}
