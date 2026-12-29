/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_read.h"
#include "storage_ref_close.h"
#include "storage_walk.h"

static uint32_t find_first(const storage_t *r, uint32_t to,
    const storage_type_t *type, uint64_t name)
{
    uint32_t k = 0;

    while (*ref_field(r, to, type->ref_at[k]) != name)
        k++;
    return (k);
}

static bool is_type_fit(const storage_t *r, uint32_t holder,
    const storage_type_t *type, uint64_t *entries)
{
    uint32_t to = get_value(r, holder, type);
    uint32_t count;
    uint64_t name;
    bool fit = true;

    for (uint32_t k = 0; fit && k < type->ref_count; k++) {
        name = *ref_field(r, to, type->ref_at[k]);
        count = name ? count_entries(r, holder, type->id, name) : 0;
        fit = count < 2 && (count || !name || type->ref_at[k] & REF_CASCADE);
        if (count && find_first(r, to, type, name) == k)
            *entries += count;
    }
    return (fit);
}

bool storage_check_names(const storage_t *r, uint32_t holder,
    uint64_t entries)
{
    walk_t walk = walk_set(r->scratch);
    uint32_t id = walk_next(r, &walk);
    uint64_t named = 0;

    while (id < r->type_room && is_type_fit(r, holder, r->types[id], &named))
        id = walk_next(r, &walk);
    return (id >= r->type_room && named == entries);
}
