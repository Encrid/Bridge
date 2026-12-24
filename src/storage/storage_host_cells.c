/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage.h"
#include "storage_value.h"

static int read_single(const storage_t *r, const storage_type_t *type,
    bridge_cell_t *out, int max)
{
    if (!type->set)
        return (0);
    if (out && max > 0)
        out[0] = (bridge_cell_t){ 0, r->w->shared + type->cells };
    return (1);
}

int storage_read_cells(const storage_t *r, const storage_type_t *type,
    bridge_cell_t *out, int max)
{
    bool none = type->kept == BRIDGE_MESSAGE;
    uint32_t at;
    int count = 0;

    none &= !BRIDGE_CUT(cells_message);
    if (none || type->kept == BRIDGE_TABLE || type->kept == BRIDGE_TOGGLE)
        return (-1);
    if (type->kept == BRIDGE_SINGLETON)
        return (read_single(r, type, out, max));
    for (uint32_t i = 1; i < r->high; i++) {
        at = get_value(r, i, type);
        if (!at)
            continue;
        if (out && count < max)
            out[count] = (bridge_cell_t){
                (uint64_t)r->index[i].generation << 32 | i,
                r->w->shared + at };
        count++;
    }
    return (count);
}
