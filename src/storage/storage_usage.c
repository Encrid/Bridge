/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_inside.h"

static uint32_t free_entities(const storage_t *r)
{
    uint32_t count = 0;
    uint32_t index = r->free_head;

    while (index) {
        count++;
        index = r->index[index].row;
    }
    for (uint32_t i = 0; r->spare && i < r->bit_words; i++)
        count += (uint32_t)__builtin_popcountll(r->spare[i]);
    return (count);
}

uint32_t storage_most_ids(const storage_t *r)
{
    const bool lost = BRIDGE_CUT(usage_most_ids);

    return ((((r->high_most > r->high) & !lost) ? r->high_most : r->high)
        - 1u);
}

uint32_t storage_most_tables(const storage_t *r)
{
    const bool lost = BRIDGE_CUT(usage_most_tables);

    return ((((r->table_most > r->table_high) & !lost) ? r->table_most
        : r->table_high) - 1u);
}

storage_usage_t storage_usage(const storage_t *r)
{
    storage_usage_t u = {};

    u.entities_peak = storage_most_ids(r);
    u.entities = r->high - 1 - free_entities(r);
    u.tables_peak = storage_most_tables(r);
    u.tables = r->table_count;
    u.references = r->ref_used;
    u.references_peak = r->ref_peak;
    return (u);
}

bool storage_is_reshaped(const storage_t *r)
{
    uint32_t i = 0;

    while (i < r->dirty_count && !r->tables[r->dirty[i]].reshaped)
        i++;
    return (i < r->dirty_count);
}
