/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "storage.h"
#include "storage_stamp.h"
#include "storage_reach.h"
#include "storage_written.h"

static bool has_changed(uint32_t number, const bridge_system_t *s,
    uint32_t now)
{
    uint32_t age = now - s->seen;

    if (!s->ran || age >= 2147483648u)
        return (true);
    return (now - number < age);
}

static bool table_changed(const storage_t *r, const bridge_system_t *s,
    uint32_t t)
{
    uint32_t now = r->w->ticks;

    for (uint32_t k = 0; k < s->terms; k++) {
        if (s->term[k].filters && has_changed(*get_stamp(r, t,
            s->term[k].touches->type->id), s, now))
            return (true);
    }
    return (false);
}

void storage_filter_spans(const storage_t *r, const bridge_system_t *s)
{
    module_t *m = s->m;
    const storage_terms_t *q = s->matched;
    bridge_query_t slot = { 0, s->span_at };
    uint32_t t;

    for (uint32_t i = 0; i < q->matched; i++) {
        t = q->list[i];
        if (!table_changed(r, s, t))
            continue;
        memcpy(m->priv + s->span_at + 4u * slot.spans, &t, sizeof(t));
        slot.spans++;
    }
    memcpy(m->priv + m->spans + (size_t)s->slot * sizeof(slot), &slot,
        sizeof(slot));
}

void storage_mark_written(storage_t *r, const bridge_system_t *s)
{
    const storage_terms_t *q = s->matched;
    uint32_t number = r->w->ticks;
    const storage_type_t *type;
    written_t walk;

    for (uint32_t k = 0; r->stamps && q && k < s->terms; k++) {
        if (!s->term[k].writes)
            continue;
        type = s->term[k].touches->type;
        if (type->kept == BRIDGE_DIRECT_INDEXED)
            stamp_cells(r, type->id, 0);
        if (type->list_count)
            stamp_items(r, type->id, number);
        walk = walk_written(r, s, k);
        for (uint32_t t = next_written(r, &walk); t;
            t = next_written(r, &walk))
            stamp_type(r, t, type, number);
    }
}
