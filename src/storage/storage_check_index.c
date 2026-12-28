/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bits.h"
#include "bridge_cut.h"
#include "storage.h"
#include "storage_set.h"
#include "storage_view.h"
#include "storage_read.h"

static bool is_entry_fit(const storage_t *r, uint32_t e)
{
    const bridge_entity_t *p = &r->index[e];
    bool spare = r->spare && bits_has(r->spare, e);
    const table_t *tab;

    if (!p->generation != !e || p->generation >= DEAD)
        return (BRIDGE_CUT(spare_unborn) && p->table == DEAD);
    if (!e)
        return (!p->table && !p->row && !set_has(r->husks, 0));
    if (p->table == DEAD)
        return (!set_has(r->husks, e) && spare == (r->ranged
            && bits_has(r->ranged, e)));
    if (!p->table)
        return (!spare && (p->row == 0 || (p->row == HELD
            && !set_has(r->husks, e))));
    if (spare || p->table >= r->table_high || !r->tables[p->table].live
        || r->tables[p->table].set)
        return (false);
    tab = &r->tables[p->table];
    return (p->row < tab->rows && get_who(r, tab)[p->row]
        == ((uint64_t)p->generation << 32 | e));
}

static uint32_t count_free(const storage_t *r, uint64_t *seated)
{
    uint32_t free = 0;
    const bridge_entity_t *p;

    for (uint32_t e = 1; e < r->high; e++) {
        p = &r->index[e];
        free += p->table == DEAD && !(r->ranged && bits_has(r->ranged, e));
        *seated += p->table && p->table != DEAD;
    }
    return (free);
}

static bool is_free_fit(const storage_t *r, uint32_t free)
{
    uint32_t e = r->free_head;
    uint32_t walked = 0;

    while (e && walked <= free) {
        if (e >= r->high || r->index[e].table != DEAD
            || (r->ranged && bits_has(r->ranged, e)))
            return (false);
        e = r->index[e].row;
        walked++;
    }
    return (!e && walked == free);
}

static uint64_t count_rows(const storage_t *r)
{
    uint64_t rows = 0;

    for (uint32_t t = 1; t < r->table_high; t++)
        if (r->tables[t].live && !r->tables[t].set)
            rows += r->tables[t].rows;
    return (rows);
}

bool storage_check_index(const storage_t *r, image_in_t *in)
{
    uint64_t seated = 0;
    uint32_t e = 0;

    while (e < r->high && is_entry_fit(r, e))
        e++;
    if (!image_check(in, e >= r->high, "an entity of the index is not where "
        "its table holds it") || !image_check(in, !storage_skips_free(r),
        "an id range passes over a free id of its own"))
        return (false);
    return (image_check(in, is_free_fit(r, count_free(r, &seated))
        && seated == count_rows(r), "the free entities do not form one "
        "list, or a row of a table has no entity"));
}
