/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage.h"
#include "storage_set.h"
#include "storage_sets.h"
#include "storage_stamp.h"

static void put(storage_changes_t *at, uint32_t table, uint32_t type)
{
    if (at->out && at->count < at->max)
        at->out[at->count] = (bridge_changed_t){ table, type };
    at->count++;
}

static bool is_apart_changed(const storage_t *r, const storage_type_t *type,
    uint32_t since)
{
    uint32_t t;

    if (type->kept == BRIDGE_MESSAGE)
        return (false);
    if (type->kept != BRIDGE_SPARSE_SET)
        return (type->kept != BRIDGE_TABLE && type->kept != BRIDGE_TOGGLE);
    t = r->set_table[type->slot];
    return (is_since(*get_stamp(r, 0, type->id), since)
        || is_since(*get_stamp(r, t, type->id), since));
}

static void list_table(const storage_t *r, uint32_t t, uint32_t since,
    storage_changes_t *at)
{
    const bridge_world_t *w = r->w;
    const storage_type_t *type;
    bool taken = r->tables[t].set * BRIDGE_CUT(changes_taken);

    if (is_since(r->row_stamps[t], since) & !taken)
        put(at, t, BRIDGE_CHANGED_ROWS);
    if (r->tables[t].set || !r->tables[t].live)
        return;
    for (uint32_t i = 0; i < w->listed_count; i++) {
        type = w->listed[i]->type;
        if (set_has(get_set(r, t), type->id)
            && is_since(*get_stamp(r, t, type->id), since))
            put(at, t, i);
    }
}

int storage_list_changes(const storage_t *r, uint32_t since,
    bridge_changed_t *out, int max)
{
    const bridge_world_t *w = r->w;
    storage_changes_t at = { out, max, 0 };

    for (uint32_t i = 0; i < w->listed_count; i++)
        if (is_apart_changed(r, w->listed[i]->type, since))
            put(&at, 0, i);
    for (uint32_t t = 1; t < r->table_high; t++)
        list_table(r, t, since, &at);
    return (at.count);
}
