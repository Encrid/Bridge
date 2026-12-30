/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_claim.h"
#include "bridge_cut.h"
#include "storage_publish.h"

static int write_once(publish_t *p)
{
    int full = storage_publish_spans(p);
    bool lists = !p->m->unseen && !(full && BRIDGE_CUT(lists_short));

    if (lists && storage_publish_lists(p) && !full)
        return (1);
    p->full = nullptr;
    return (full);
}

static int write_all(publish_t *p)
{
    if (!write_once(p))
        return (0);
    if (BRIDGE_CUT(publish_packed))
        return (1);
    p->again = true;
    return (write_once(p));
}

int storage_publish(storage_t *r, module_t *m, const char **list)
{
    publish_t p = { .r = r, .m = m, .end = (uint64_t)m->spans + m->spans_len };
    uint32_t used = 0;

    p.tables = m->unseen ? 1 : r->table_room + 1;
    p.all = r->w->layout_moved || m->unseen;
    p.again = p.all;
    lay_private(&p);
    BRIDGE_CLAIM((p.at <= p.end) | BRIDGE_CUT(find_room));
    storage_publish_cells(&p);
    storage_publish_access(&p);
    if (write_all(&p)) {
        *list = p.full;
        return (1);
    }
    used = (uint32_t)(p.at - m->spans);
    m->spans_peak = used > m->spans_peak ? used : m->spans_peak;
    return (0);
}

void storage_end_publish(storage_t *r)
{
    uint32_t *rows = (uint32_t *)(void *)(r->w->shared + r->w->directory);
    uint32_t *blocks = rows + r->table_room + 1;
    uint32_t t;

    for (uint32_t i = 0; i < r->dirty_count; i++) {
        t = r->dirty[i];
        rows[t] = r->tables[t].rows;
        blocks[t] = r->tables[t].block;
        storage_note_filled(r, t);
        r->tables[t].touched = false;
        r->tables[t].reshaped = false;
    }
    r->dirty_count = 0;
    for (t = 1; t < r->table_high; t++)
        if (r->tables[t].live)
            storage_count_table(r, t);
}
