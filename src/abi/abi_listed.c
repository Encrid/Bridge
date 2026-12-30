/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "abi_describe.h"
#include "bridge_cut.h"

static int compare_names(const void *a, const void *b)
{
    const declared_type_t *const *x = a;
    const declared_type_t *const *y = b;

    return (strcmp((*x)->name, (*y)->name));
}

void abi_list_types(bridge_world_t *w)
{
    uint32_t i = 0;

    w->listed_count = 0;
    while (i < w->type_count) {
        if (!w->types[i]->superseded || BRIDGE_CUT(listed_replaced))
            w->listed[w->listed_count++] = w->types[i];
        i++;
    }
    qsort(w->listed, w->listed_count, sizeof(*w->listed), compare_names);
}

static int compare_name(const char *name, size_t len,
    const declared_type_t *c)
{
    size_t size = strlen(c->name);
    int order;

    if (BRIDGE_CUT(name_ends))
        len = strnlen(name, len);
    order = memcmp(name, c->name, len < size ? len : size);
    return (order ? order : (len > size) - (len < size));
}

declared_type_t *abi_find_listed(const bridge_world_t *w, const char *name,
    size_t len)
{
    uint32_t low = 0;
    uint32_t high = w->listed_count;
    uint32_t mid;
    int order;

    while (low < high) {
        mid = low + (high - low) / 2;
        order = compare_name(name, len, w->listed[mid]);
        if (!order)
            return (w->listed[mid]);
        if (order < 0)
            high = mid;
        else
            low = mid + 1;
    }
    return (nullptr);
}

void *abi_grow_types(bridge_world_t *w)
{
    size_t room = (w->type_count + 1) * sizeof(*w->types);
    declared_type_t **types = realloc(w->types, 2 * room);

    if (!types)
        return (nullptr);
    w->types = types;
    w->listed = types + w->type_count + 1;
    abi_list_types(w);
    return (types);
}
