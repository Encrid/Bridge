/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "abi_describe.h"
#include "bridge_inside.h"

static const declared_type_t *find_type(const bridge_world_t *w,
    const char *name, uint32_t index)
{
    if (!name)
        return (index < w->listed_count ? w->listed[index] : nullptr);
    return (abi_find_listed(w, name, strlen(name)));
}

static int64_t describe_now(bridge_world_t *w, const char *name,
    uint32_t index, bridge_buffer_t out)
{
    describing_t d = { .base = out.at };
    uint64_t size;

    d.c = find_type(w, name, index);
    if (!d.c)
        return (0);
    size = abi_measure_description(d.c);
    if (size > UINT32_MAX)
        return (-1);
    if (size > out.len)
        return ((int64_t)size);
    d.constants = (uint32_t)abi_get_constants_at(&d.c->s);
    abi_write_description(&d);
    return ((int64_t)size);
}

int64_t bridge_describe(bridge_world_t *w, const char *name, uint32_t index,
    bridge_buffer_t out)
{
    int64_t result;

    if (!bridge_own(w))
        return (-1);
    result = describe_now(w, name, index, out);
    bridge_leave(w, true);
    return (result);
}

int bridge_count_types(bridge_world_t *w)
{
    int result;

    if (!bridge_own(w))
        return (-1);
    result = (int)w->listed_count;
    bridge_leave(w, true);
    return (result);
}

int64_t bridge_read_list(bridge_world_t *w, bridge_list_ref_t ref,
    const void **items, uint32_t *room)
{
    const declared_type_t *c;
    storage_list_view_t view = {};
    int64_t result = -1;

    if (!bridge_own(w))
        return (-1);
    c = items && ref.type < w->listed_count ? w->listed[ref.type] : nullptr;
    if (c)
        result = storage_read_list(w->storage, c->type, &ref, &view);
    if (result >= 0)
        *items = view.items;
    if (result >= 0 && room)
        *room = view.room;
    bridge_leave(w, true);
    return (result);
}
