/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage_publish.h"

static void put_spans(publish_t *p, uint32_t q, uint64_t at)
{
    module_t *m = p->m;
    storage_terms_t *s = m->systems[q]->matched;
    bridge_query_t *slot = (bridge_query_t *)(m->priv + m->spans) + q;

    slot->spans = 0;
    slot->at = (uint32_t)at;
    m->systems[q]->span_at = (uint32_t)at;
    if (!s)
        return;
    memcpy(m->priv + at, s->list, (size_t)s->matched * BRIDGE_SPAN_SIZE);
    slot->spans = s->matched;
    s->changed = false;
}

static int write_every_span(publish_t *p)
{
    module_t *m = p->m;
    storage_terms_t *s;
    uint32_t q = 0;

    p->at = p->start;
    while (q < m->system_count) {
        s = m->systems[q]->matched;
        m->systems[q]->span_room = s ? s->matched : 0;
        if (p->at + 4ull * m->systems[q]->span_room > p->end)
            return (1);
        put_spans(p, q, p->at);
        p->at += 4ull * m->systems[q]->span_room;
        q++;
    }
    p->at = (p->at + 7u) & ~7ull;
    if (p->at > p->end)
        return (1);
    m->spans_end = (uint32_t)p->at;
    p->again = true;
    return (0);
}

static bool move_spans(publish_t *p, uint32_t q)
{
    module_t *m = p->m;
    uint32_t count = m->systems[q]->matched->matched;
    uint64_t end = (p->at + 4ull * count + 7u) & ~7ull;

    if (count <= m->systems[q]->span_room) {
        put_spans(p, q, m->systems[q]->span_at);
        return (true);
    }
    if (end > p->end)
        return (false);
    put_spans(p, q, p->at);
    m->systems[q]->span_room = count;
    m->spans_end = (uint32_t)end;
    p->at = end;
    p->again = true;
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
        if (s && s->changed && !move_spans(p, q))
            return (write_every_span(p));
        q++;
    }
    return (0);
}
