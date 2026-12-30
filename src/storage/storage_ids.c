/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "storage_list.h"
#include "storage_unload.h"

static uint32_t take_index(storage_t *r, uint32_t range)
{
    uint32_t index = r->free_head;

    if (range)
        return (storage_take_ranged(r, range - 1));
    if (index) {
        r->free_head = r->index[index].row;
        return (index);
    }
    if (r->high >= r->w->entities)
        return (0);
    index = r->high;
    r->high++;
    r->index[index].generation = 1;
    return (index);
}

uint32_t storage_reserve(storage_t *r, uint32_t range, uint64_t *ids,
    uint32_t want)
{
    uint32_t count = 0;
    uint32_t index = count < want ? take_index(r, range) : 0;
    bridge_entity_t *p;

    while (index) {
        p = &r->index[index];
        p->table = 0;
        p->row = HELD;
        stamp_page(r, index);
        ids[count] = (uint64_t)p->generation << 32 | index;
        count++;
        index = count < want ? take_index(r, range) : 0;
    }
    return (count);
}

static bool is_over(const storage_t *r, const uint64_t *ids)
{
    const module_t *m = r->w->modules;

    while (m && (uintptr_t)(m->ids + m->id_next) + 8ull * (uint64_t)m->spawns
        != (uintptr_t)ids)
        m = m->next;
    return (m != nullptr);
}

void storage_release(storage_t *r, const uint64_t *ids, uint32_t count)
{
    uint32_t i = 0;

    while (i < count) {
        destroy_entity(r, (uint32_t)ids[i]);
        i++;
    }
    if (!(BRIDGE_CUT(given_names) || (BRIDGE_CUT(names_over)
        && is_over(r, ids))))
        storage_mend_refs(r);
}
