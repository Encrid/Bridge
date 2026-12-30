/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "bridge_cut.h"
#include "storage.h"
#include "storage_stamp.h"
#include "storage_reach.h"
#include "storage_written.h"

static bool has_changed(uint32_t number, const bridge_system_t *s,
    uint32_t now)
{
    uint32_t age = now - s->seen;

    if (!s->ran || age > STAMP_AGE)
        return (true);
    return (now - number < age);
}

static bool is_walked(const storage_t *r, const bridge_system_t *s,
    uint32_t t)
{
    uint32_t now = r->w->ticks;

    if (!s->filters)
        return (true);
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
    uint32_t count = BRIDGE_CUT(filter_matched) ? q->matched : s->shown;
    uint32_t t;

    for (uint32_t i = 0; i < count; i++) {
        t = q->list[i];
        if (!is_walked(r, s, t))
            continue;
        memcpy(m->priv + s->span_at + 4u * slot.spans, &t, sizeof(t));
        slot.spans++;
    }
    memcpy(m->priv + m->spans + (size_t)s->slot * sizeof(slot), &slot,
        sizeof(slot));
}

static void mark_tables(storage_t *r, const bridge_system_t *s, uint32_t k)
{
    const storage_type_t *type = s->term[k].touches->type;
    written_t walk = walk_written(r, s, k);
    uint32_t t = next_written(r, &walk);
    bool every = BRIDGE_CUT(stamps_unwalked);

    while (t) {
        if ((walk.apart || is_walked(r, s, t)) | every)
            stamp_type(r, t, type, r->w->ticks);
        t = next_written(r, &walk);
    }
}

void storage_mark_written(storage_t *r, const bridge_system_t *s)
{
    const storage_type_t *type;

    for (uint32_t k = 0; r->stamps && s->matched && k < s->terms; k++) {
        if (!s->term[k].writes)
            continue;
        type = s->term[k].touches->type;
        if (type->kept == BRIDGE_DIRECT_INDEXED)
            stamp_cells(r, type->id, 0);
        if (type->list_count)
            stamp_items(r, type->id, r->w->ticks);
        mark_tables(r, s, k);
    }
}
