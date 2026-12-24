/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_reach.h"
#include "storage_read.h"
#include "storage_set.h"
#include "storage_view.h"

static bool is_live(const storage_t *r, uint32_t e)
{
    const bridge_entity_t *p = &r->index[e];

    return (p->table != DEAD && (p->table || p->row != HELD));
}

static bool is_given_fit(const storage_t *r, uint32_t slot)
{
    const uint64_t *given = get_given(r, slot);
    uint32_t e = 0;

    while (e < r->high && (!set_has(given, e) || (e && is_live(r, e))))
        e++;
    return (e >= r->high);
}

static bool is_set_fit(const storage_t *r, uint32_t t)
{
    const table_t *tab = &r->tables[t];
    const uint64_t *who = get_who(r, tab);
    const uint32_t *where = get_where(r, tab->set - 1u);
    const bridge_entity_t *p;
    uint32_t e;

    if (r->set_table[tab->set - 1u] != t)
        return (false);
    for (uint32_t row = 0; row < tab->rows; row++) {
        e = (uint32_t)who[row];
        p = &r->index[e];
        if (!is_live(r, e) || where[e] != row + 1u
            || who[row] >> 32 != p->generation)
            return (false);
    }
    return (true);
}

bool storage_check_sets(const storage_t *r, image_in_t *in)
{
    uint32_t t = 1;
    uint32_t slot = 0;

    while (t < r->table_high && (!r->tables[t].live || !r->tables[t].set
        || is_set_fit(r, t)))
        t++;
    while (slot < r->direct_room && (!r->direct_type[slot]
        || is_given_fit(r, slot)))
        slot++;
    return (image_check(in, t >= r->table_high, "a row of a sparse set "
        "holds no live entity, or two rows hold one entity")
        && image_check(in, slot >= r->direct_room, "a direct-indexed cell "
        "is given to no live entity"));
}

void storage_restore_who(const storage_t *r, image_in_t *in,
    const table_t *tab, uint32_t rows)
{
    const uint8_t *at = image_take(in, 8ull * rows);
    uint64_t id;

    for (uint32_t row = 0; at && row < rows; row++) {
        memcpy(&id, at + 8u * row, 8);
        if (!image_check(in, (uint32_t)id && (uint32_t)id < in->high, "a "
            "row holds an id outside the entity index"))
            return;
    }
    if (!at || !in->write)
        return;
    memcpy(get_who(r, tab), at, 8ull * rows);
    memcpy(r->w->shared + tab->block, at, 8ull * rows);
}
