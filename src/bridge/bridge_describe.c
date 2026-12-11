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

int bridge_read_text(bridge_world_t *w, uint32_t at, uint32_t len,
    const char **bytes)
{
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner && bytes)
        result = at >= w->arena && (uint64_t)at + len
            <= (uint64_t)w->arena + w->arena_len;
    if (result == 1)
        *bytes = (const char *)w->shared + at;
    bridge_leave(w, owner);
    return (result);
}
