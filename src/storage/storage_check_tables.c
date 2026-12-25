/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage.h"
#include "storage_read.h"
#include "storage_table.h"

static bool is_free_fit(const storage_t *r)
{
    uint32_t idle = 0;
    uint32_t walked = 0;
    uint32_t t = r->table_free;

    for (uint32_t k = 1; k < r->table_high; k++)
        idle += !r->tables[k].live;
    while (t && walked <= idle) {
        if (r->tables[t].live)
            return (false);
        t = r->table_next[t];
        walked++;
    }
    return (!t && walked == idle);
}

static bool is_keep_fit(const storage_t *r)
{
    uint32_t kept = 0;
    uint32_t walked = 0;
    uint32_t prev = 0;
    uint32_t t = r->keep_head;

    for (uint32_t k = 1; k < r->table_high; k++)
        kept += r->tables[k].kept;
    while (t) {
        if (!r->tables[t].kept || r->tables[t].keep_prev != prev)
            return (false);
        prev = t;
        t = r->tables[t].keep_next;
        walked++;
    }
    return (walked == kept && r->keep_tail == prev);
}

static bool is_list_fit(const storage_t *r, const storage_terms_t *s)
{
    uint32_t t;

    for (uint32_t k = 0; k < s->matched; k++) {
        t = s->list[k];
        if (t >= r->table_high || s->pos[t] != k + 1u
            || (k && s->list[k - 1] >= t))
            return (false);
    }
    for (t = 1; t < r->table_high; t++)
        if ((r->tables[t].live && terms_read(r, s, t)) != (s->pos[t] != 0))
            return (false);
    return (true);
}

static bool is_named_fit(const storage_t *r)
{
    for (uint32_t t = 1; t < r->table_high; t++)
        if (r->tables[t].named && find_table(r, get_set(r, t)) != t)
            return (false);
    for (uint32_t i = 0; i < r->system_count; i++)
        if (!is_list_fit(r, r->systems[i]))
            return (false);
    return (true);
}

bool storage_check_tables(const storage_t *r, image_in_t *in)
{
    bool over = r->table_count > r->w->tables;

    if (!image_check(in, !over | BRIDGE_CUT(tables_over), "its tables are "
        "more than [budget] tables"))
        return (false);
    return (image_check(in, is_free_fit(r) && is_keep_fit(r), "the free "
        "or kept tables do not form one list") && image_check(in,
        is_named_fit(r), "two tables hold one set, or a system does not "
        "list the tables it matches"));
}
