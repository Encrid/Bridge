/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage_publish.h"
#include "storage_table.h"

static storage_terms_t *match_tables(const storage_t *r, storage_terms_t *s)
{
    uint32_t t = 1;

    while (t < r->table_high) {
        if (r->tables[t].live && terms_read(r, s, t)) {
            s->filled += r->tables[t].filled;
            s->list[s->matched] = t;
            s->matched++;
            s->pos[t] = s->matched;
        }
        t++;
    }
    return (s);
}

storage_terms_t *storage_match_aside(storage_t *r, const bridge_system_t *s)
{
    if (BRIDGE_CUT(shutdown_query) && r->w->layout_moved > 1)
        return (nullptr);
    if (!s->parked || !s->terms)
        return (s->matched);
    return (match_tables(r, storage_lay_terms(r, r->terms_room, s->asked,
        s->terms)));
}

storage_terms_t *storage_add_system(storage_t *r, const storage_term_t *terms,
    uint32_t count)
{
    storage_terms_t *s = match_tables(r, storage_take_terms(r, terms,
        count));

    r->systems[r->system_count] = s;
    r->system_count++;
    return (s);
}
