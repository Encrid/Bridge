/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_PUBLISH_H
    #define BRIDGE_SRC_STORAGE_PUBLISH_H

    #include <string.h>

    #include "bridge_cut.h"
    #include "storage_inside.h"
    #include "storage_sets.h"

typedef struct {
    storage_t *r;
    module_t *m;
    uint32_t *cell;
    uint32_t *kept;
    uint32_t *stride;
    uint32_t *write;
    uint32_t *kind;
    uint32_t *lists;
    uint32_t *owned;
    uint8_t *access;
    uint32_t tables;
    uint64_t at;
    uint64_t start;
    uint64_t end;
    bool all;
    bool again;
    const char *full;
} publish_t;

int storage_write_messages(publish_t *p, uint32_t q);
int storage_write_triggers(publish_t *p, uint32_t q);

typedef struct {
    const storage_t *r;
    const bridge_system_t *sys;
    const storage_terms_t *s;
    uint64_t id;
    bool led;
} row_test_t;

static inline uint64_t get_slot_bytes(const module_t *m)
{
    return ((uint64_t)sizeof(bridge_query_t) * m->system_count
        + (uint64_t)sizeof(bridge_list_t) * m->observer_count);
}

static inline uint64_t count_span_bytes(uint32_t systems, uint32_t observers,
    uint32_t types, uint32_t tables)
{
    uint64_t need = (uint64_t)sizeof(bridge_query_t) * systems
        + (uint64_t)sizeof(bridge_list_t) * observers + 4ull * types * tables
        + 20ull * types + 4ull + 8ull * BRIDGE_OWNED_CAP
        + ((uint64_t)systems + observers) * types;

    return ((need + 7u) & ~7ull);
}

static inline void lay_private(publish_t *p)
{
    module_t *m = p->m;
    uint32_t tables = p->tables;

    p->cell = (uint32_t *)(m->priv + m->spans + get_slot_bytes(m));
    p->kept = p->cell + (size_t)m->declared_count * tables;
    p->stride = p->kept + m->declared_count;
    p->write = p->stride + m->declared_count;
    p->kind = p->write + m->declared_count;
    p->lists = p->kind + m->declared_count;
    p->owned = p->lists + m->declared_count;
    p->access = (uint8_t *)(p->owned + 1 + 2 * BRIDGE_OWNED_CAP
        - BRIDGE_CUT(owned_room));
    m->access_at = (uint32_t)(p->access - m->priv);
    p->at = m->spans + count_span_bytes(m->system_count, m->observer_count,
        m->declared_count, tables);
    p->start = p->at;
}

static inline void empty_slots(publish_t *p)
{
    module_t *m = p->m;

    p->at = p->start;
    m->spans_end *= BRIDGE_CUT(end_left);
    if (!BRIDGE_CUT(spans_left))
        memset(m->priv + m->spans, 0, (size_t)get_slot_bytes(m));
}

static inline bool has_declared(const storage_t *r, const module_t *m,
    uint32_t t)
{
    const uint64_t *set = get_set(r, t);
    uint64_t met = 0;
    uint32_t w = 0;

    while (w < r->words) {
        met |= set[w] & m->writable[r->words + w];
        w++;
    }
    return (met != 0);
}

void storage_publish_cells(publish_t *p);

void storage_publish_access(publish_t *p);

[[nodiscard]] int storage_publish_spans(publish_t *p);

[[nodiscard]] int storage_publish_lists(publish_t *p);

[[nodiscard]] storage_terms_t *storage_match_aside(storage_t *r,
    const bridge_system_t *s);

uint32_t storage_pick_lead(const storage_t *r, storage_terms_t *s);

[[nodiscard]] int storage_publish_targets(publish_t *p);

#endif
