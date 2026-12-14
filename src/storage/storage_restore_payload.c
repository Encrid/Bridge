/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_read.h"

static bool is_lists_fit(const declared_type_t *c, const uint8_t *value,
    uint32_t size)
{
    uint64_t base = (c->size + 7ull) & ~7ull;
    const storage_list_t *l;
    bridge_items_t head;

    for (uint32_t k = 0; k < c->list_count; k++) {
        l = &c->lists[k];
        memcpy(&head, value + l->at, sizeof(head));
        if (!head.at && head.count > l->room)
            return (false);
        if (head.at && (head.at < base || head.at % 8u || head.at
            + (uint64_t)head.count * l->item > size))
            return (false);
    }
    return (true);
}

static bool is_resize_fit(const storage_t *r, const change_t *ch,
    const uint8_t *value)
{
    const storage_type_t *type = ch->c->type;
    uint32_t pair[2];
    uint32_t k = 0;

    memcpy(pair, value, sizeof(pair));
    while (k < type->list_count && type->lists[k].at != pair[0])
        k++;
    return (k < type->list_count
        && (uint64_t)pair[1] * type->lists[k].item <= r->w->heap_len);
}

static bool is_clone_fit(const uint8_t *value, uint32_t size, uint32_t high)
{
    uint64_t made;

    for (uint32_t i = 0; i < size / 16u; i++) {
        memcpy(&made, value + 16u * i + 8u, 8);
        if (!(uint32_t)made || (uint32_t)made >= high)
            return (false);
    }
    return (true);
}

bool storage_check_payload(const storage_t *r, const change_t *ch,
    const uint8_t *value, uint32_t high)
{
    if (ch->op == CHANGE_CLONE)
        return (is_clone_fit(value, ch->size, high));
    if (ch->op == CHANGE_RESIZE)
        return (is_resize_fit(r, ch, value));
    if (ch->op == CHANGE_ATTACH && ch->c->list_count)
        return (is_lists_fit(ch->c, value, ch->size));
    return (true);
}
