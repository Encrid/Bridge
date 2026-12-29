/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_inside.h"

void storage_note_filled(storage_t *r, uint32_t t)
{
    table_t *tab = &r->tables[t];
    bool filled = tab->live && tab->rows > 0;
    storage_terms_t *s;

    if (filled == tab->filled && !BRIDGE_CUT(filled_again))
        return;
    tab->filled = filled;
    for (uint32_t i = 0; i < r->system_count; i++) {
        s = r->systems[i];
        if (s->pos[t])
            s->filled += filled ? 1 : (uint32_t)-1;
    }
}

bool storage_holds_rows(const storage_terms_t *s)
{
    return (storage_renews(s) ? s->lead_rows : s->filled > 0);
}

bool storage_renews(const storage_terms_t *s)
{
    return (s->picks || s->follows);
}

void storage_keep_lead(storage_terms_t *s, bool holds)
{
    s->lead_rows = holds && storage_renews(s);
}
