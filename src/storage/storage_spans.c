/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage_publish.h"

uint32_t storage_pick_lead(const storage_t *r, storage_terms_t *s)
{
    const storage_type_t *type;
    uint32_t best = 0;
    uint32_t t;

    for (uint32_t i = 0; i < s->count; i++) {
        type = r->types[s->type[i]];
        if (type->kept != BRIDGE_SPARSE_SET || (s->oper[i] != BRIDGE_AND
            && s->oper[i] != STORAGE_PROBED))
            continue;
        t = r->set_table[type->slot];
        if (!t) {
            s->lead_rows = false;
            return (0);
        }
        if (!best || r->tables[t].rows < r->tables[best].rows)
            best = t;
    }
    s->lead_rows = r->tables[best].rows > 0;
    return (best);
}

static void put_spans(publish_t *p, uint32_t q, storage_terms_t *s,
    uint64_t at)
{
    module_t *m = p->m;
    bridge_query_t *slot = (bridge_query_t *)(m->priv + m->spans) + q;
    uint32_t lead[1];
    const uint32_t *list;

    slot->at = (uint32_t)at;
    m->systems[q]->span_at = (uint32_t)at;
    m->systems[q]->shown = s ? s->matched : 0;
    if (!s)
        return;
    list = s->picks ? lead : s->list;
    lead[0] = s->picks ? storage_pick_lead(p->r, s) : 0;
    slot->spans = s->picks ? lead[0] != 0 : s->matched;
    memcpy(m->priv + at, list, (size_t)slot->spans * BRIDGE_SPAN_SIZE);
    slot->spans *= !s->follows;
    s->changed = false;
}

static int write_every_span(publish_t *p)
{
    module_t *m = p->m;
    storage_terms_t *s;
    bool full = false;

    empty_slots(p);
    for (uint32_t q = 0; q < m->system_count; q++) {
        s = m->unseen ? nullptr : storage_match_aside(p->r, m->systems[q]);
        if (s && p->at + 4ull * (s->matched | s->picks) > p->end) {
            s = nullptr;
            full = true;
        }
        m->systems[q]->span_room = s ? s->matched | s->picks : 0;
        put_spans(p, q, s, p->at);
        p->at += 4ull * m->systems[q]->span_room;
    }
    p->at = (p->at + 7u) & ~7ull;
    if (full || p->at > p->end)
        return (1);
    m->spans_end = (uint32_t)p->at;
    return (0);
}

static bool move_spans(publish_t *p, uint32_t q)
{
    module_t *m = p->m;
    storage_terms_t *s = m->systems[q]->matched;
    uint32_t count = s->matched | s->picks;
    uint64_t end = (p->at + 4ull * count + 7u) & ~7ull;

    if (count <= m->systems[q]->span_room) {
        put_spans(p, q, s, m->systems[q]->span_at);
        return (true);
    }
    if (end > p->end)
        return (false);
    put_spans(p, q, s, p->at);
    m->systems[q]->span_room = count;
    m->spans_end = (uint32_t)end;
    p->at = end;
    return (true);
}

int storage_publish_spans(publish_t *p)
{
    module_t *m = p->m;
    storage_terms_t *s;
    uint32_t q = 0;

    if (p->again || !m->spans_end)
        return (write_every_span(p));
    p->at = m->spans_end;
    while (q < m->system_count) {
        s = m->systems[q]->matched;
        if (s && (s->changed || s->picks) && !move_spans(p, q))
            return (write_every_span(p));
        q++;
    }
    return (0);
}
