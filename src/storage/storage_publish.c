/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage_publish.h"

static int write_list(publish_t *p, uint32_t q)
{
    module_t *m = p->m;
    const bridge_system_t *sys = m->observers[q];
    uint32_t queries = (uint32_t)sizeof(bridge_query_t) * m->system_count;
    bridge_list_t *slot = (bridge_list_t *)(m->priv + m->spans + queries) + q;
    bridge_trigger_t trigger = {};

    if (sys->events & BRIDGE_ON_MESSAGE)
        return (storage_write_messages(p, q));
    if (p->at + (uint64_t)sys->pending_count * sizeof(trigger) > p->end)
        return (1);
    slot->count = sys->pending_count;
    slot->at = (uint32_t)p->at;
    for (uint32_t k = 0; k < sys->pending_count; k++) {
        trigger.id = sys->pending[k].id;
        trigger.events = sys->pending[k].events;
        memcpy(m->priv + p->at, &trigger, sizeof(trigger));
        p->at += sizeof(trigger);
    }
    return (0);
}

int storage_publish_lists(publish_t *p)
{
    module_t *m = p->m;
    uint32_t pending = 0;
    uint32_t q = 0;

    if (storage_publish_targets(p))
        return (1);
    for (; q < m->observer_count; q++)
        pending |= m->observers[q]->pending_count;
    if (!pending && !m->had_triggers && !p->again)
        return (0);
    q = 0;
    while (q < m->observer_count && !write_list(p, q))
        q++;
    if (q < m->observer_count) {
        p->full = m->observers[q]->name;
        return (1);
    }
    m->had_triggers = pending != 0;
    return (0);
}

int storage_publish(storage_t *r, module_t *m, const char **list)
{
    publish_t p = { .r = r, .m = m, .end = (uint64_t)m->spans + m->spans_len };
    uint32_t tables = r->table_room + 1;
    uint32_t slots = (uint32_t)sizeof(bridge_query_t) * m->system_count
        + (uint32_t)sizeof(bridge_list_t) * m->observer_count;
    uint32_t used = 0;

    p.all = r->w->layout_moved;
    p.again = p.all;
    lay_private(&p, tables, slots);
    if (p.at > p.end)
        return (1);
    storage_publish_cells(&p);
    storage_publish_access(&p);
    if (storage_publish_spans(&p) || storage_publish_lists(&p)) {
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
        if (r->tables[t].live)
            storage_count_table(r, t);
        r->tables[t].touched = false;
        r->tables[t].reshaped = false;
    }
    r->dirty_count = 0;
}

uint32_t storage_count_tables(storage_t *r)
{
    return (r->table_room + 1);
}
