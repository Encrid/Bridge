/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_declare.h"

constexpr uint32_t LISTS = 1u << SCHEMA_TEXT | 1u << SCHEMA_LIST;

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
