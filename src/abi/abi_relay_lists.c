/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_declare.h"

constexpr uint32_t LISTS = 1u << SCHEMA_TEXT | 1u << SCHEMA_LIST;
constexpr uint32_t HEAD = sizeof(bridge_items_t);

static bool is_same_list(const schema_field_t *old, const schema_field_t *new)
{
    return (new->kind == SCHEMA_LIST && new->item == old->item
        && new->room == old->room && new->type == old->type);
}

int abi_check_relay_list(relaying_t *l, const char *path,
    const schema_field_t *old, const schema_field_t *new)
{
    if (!l->live || !(LISTS >> old->kind & 1))
        return (0);
    if (!new)
        return (abi_refuse(l->m, "field '%s' is a list or a string, and a "
            "reload keeps each one that a type had", path));
    if (old->kind == SCHEMA_TEXT || is_same_list(old, new))
        return (0);
    return (abi_refuse(l->m, "field '%s' is a list whose items or room are "
        "not as they were, and a reload keeps the items of a list as they "
        "are", path));
}

int abi_relay_list(relaying_t *l, const relay_at_t *at,
    const schema_field_t *old, const schema_field_t *new)
{
    bridge_items_t head;
    schema_field_t was = { .offset = old->offset + HEAD, .kind = old->item,
        .type = old->type, .size = old->item_size };
    schema_field_t is = { .offset = new->offset + HEAD, .kind = new->item,
        .type = new->type, .size = new->item_size };

    memcpy(&head, l->bytes + at->from + old->offset, sizeof(head));
    if (head.at || head.count > old->room)
        return (abi_refuse(l->m, "field '%s' states %u items at %u, and a "
            "relay reads only the room of %u items in the value", at->path,
            head.count, head.at, old->room));
    if (head.count > new->room)
        return (abi_refuse(l->m, "field '%s' holds %u items, and its room is "
            "%u here: a relay drops no item", at->path, head.count,
            new->room));
    abi_add_run(l, at->from + old->offset, at->to + new->offset, HEAD);
    was.count = head.count;
    is.count = head.count;
    return (abi_relay_cells(l, at, &was, &is));
}
