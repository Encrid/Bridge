/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "abi_describe.h"
#include "bridge_inside.h"

static const declared_type_t *find_type(const bridge_world_t *w,
    const char *name, uint32_t index)
{
    if (!name)
        return (index < w->listed_count ? w->listed[index] : nullptr);
    return (abi_find_listed(w, name));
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
    if (size > out.len)
        return ((int64_t)size);
    d.constants = (uint32_t)abi_get_constants_at(&d.c->s);
    abi_write_description(&d);
    return ((int64_t)size);
}

int64_t bridge_describe(bridge_world_t *w, const char *name, uint32_t index,
    bridge_buffer_t out)
{
    bool owner;
    int64_t result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner)
        result = describe_now(w, name, index, out);
    bridge_leave(w, owner);
    return (result);
}

int bridge_count_types(bridge_world_t *w)
{
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner)
        result = (int)w->listed_count;
    bridge_leave(w, owner);
    return (result);
}

int64_t bridge_read_list(bridge_world_t *w, bridge_list_ref_t ref,
    const void **items, uint32_t *room)
{
    const declared_type_t *c;
    storage_list_view_t view = {};
    bool owner;
    int64_t result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    c = owner && items && ref.type < w->listed_count ? w->listed[ref.type]
        : nullptr;
    if (c)
        result = storage_read_list(w->storage, c->type, &ref, &view);
    if (result >= 0)
        *items = view.items;
    if (result >= 0 && room)
        *room = view.room;
    bridge_leave(w, owner);
    return (result);
}
