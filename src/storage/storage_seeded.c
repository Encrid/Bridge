/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "bridge_cut.h"
#include "storage_inside.h"

static bool is_seat_free(const storage_t *r, const storage_type_t *type,
    const storage_seed_t *s)
{
    if (s->id >= r->type_room || r->types[s->id])
        return (false);
    if (type->kept == BRIDGE_SPARSE_SET)
        return (s->slot < r->set_room
            && (!r->set_type[s->slot] || BRIDGE_CUT(seed_taken)));
    if (type->kept == BRIDGE_DIRECT_INDEXED)
        return (s->slot < r->direct_room && !r->direct_type[s->slot]);
    return (s->slot == type->slot);
}

void storage_seat_seed(const storage_t *r, const char *name,
    storage_type_t *type)
{
    size_t len = name ? strlen(name) : 0;
    const storage_seed_t *s;

    for (uint32_t i = 0; name && i < r->seed_count; i++) {
        s = &r->seeds[i];
        if (s->len != len || memcmp(s->name, name, len))
            continue;
        if (is_seat_free(r, type, s)) {
            type->id = s->id;
            type->slot = s->slot;
        }
        return;
    }
}

void storage_drop_seeds(storage_t *r)
{
    free(r->seeds);
    free(r->seed_text);
    r->seeds = nullptr;
    r->seed_text = nullptr;
    r->seed_count = 0;
}
