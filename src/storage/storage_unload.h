/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_UNLOAD_H
    #define BRIDGE_SRC_STORAGE_UNLOAD_H

    #include "bridge_cut.h"
    #include "storage_husk.h"
    #include "storage_list.h"
    #include "storage_make.h"
    #include "storage_tell.h"

static inline void destroy_entity(storage_t *r, uint32_t index)
{
    uint64_t id = (uint64_t)r->index[index].generation << 32 | index;
    uint32_t from = r->index[index].table;

    get_carried(r, index, r->before);
    tell_observers(r, &(seen_t){ id, r->before, nullptr, nullptr });
    storage_doom_gone(r, index, r->before, nullptr);
    kill_entity(r, index);
    if (from && !r->tables[from].rows)
        free_table(r, from);
}

static inline void sweep_sets(storage_t *r)
{
    uint32_t t;
    uint32_t slot = 0;

    while (slot < r->set_room) {
        t = r->set_table[slot];
        if (t && !r->tables[t].rows)
            free_table(r, t);
        slot++;
    }
}

static inline void see_less(storage_t *r, uint32_t index,
    const storage_type_t *type, uint64_t *left)
{
    get_carried(r, index, r->before);
    set_copy(r, left, r->before);
    set_take(left, type->id);
}

static inline bool is_swept(const storage_t *r, uint32_t index,
    enum bridge_on_unload policy, const uint64_t *left)
{
    bool sweeps = !BRIDGE_CUT(unload_sweep);

    if (!set_is_empty(r, left))
        return (false);
    return (((policy == BRIDGE_SWEEP) & sweeps) || is_husk(r, index));
}

#endif
