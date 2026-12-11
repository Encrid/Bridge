/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_inside.h"

static const storage_type_t *get_type(const bridge_world_t *w,
    uint32_t type)
{
    return (type < w->listed_count ? w->listed[type]->type : nullptr);
}

int bridge_list_tables(bridge_world_t *w, bridge_table_row_t *out, int max)
{
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner)
        result = storage_list_tables(w->storage, out, max);
    bridge_leave(w, owner);
    return (result);
}

int bridge_table_types(bridge_world_t *w, uint32_t table, uint32_t *out,
    int max)
{
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    if (owner)
        result = storage_table_types(w->storage, table, out, max);
    bridge_leave(w, owner);
    return (result);
}

int bridge_read_column(bridge_world_t *w, uint32_t table, uint32_t type,
    bridge_column_t *out)
{
    const storage_type_t *t;
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    t = owner && out ? get_type(w, type) : nullptr;
    if (t)
        result = storage_read_column(w->storage, table, t, out);
    bridge_leave(w, owner);
    return (result);
}

int bridge_read_cells(bridge_world_t *w, uint32_t type, bridge_cell_t *out,
    int max)
{
    const storage_type_t *t;
    bool owner;
    int result = -1;

    if (!bridge_enter(w, &owner))
        return (-1);
    t = owner ? get_type(w, type) : nullptr;
    if (t)
        result = storage_read_cells(w->storage, t, out, max);
    bridge_leave(w, owner);
    return (result);
}
