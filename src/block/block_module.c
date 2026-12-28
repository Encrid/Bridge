/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "block.h"
#include "bridge_cut.h"

int block_refill(bridge_world_t *w, module_t *m)
{
    uint32_t want = m->spawns > 0 ? (uint32_t)m->spawns : 0;
    uint32_t kept = m->id_count - m->id_next;
    bool fit = !BRIDGE_CUT(spawns_fit);

    if (kept > want) {
        m->ids_log.tick = w->ticks;
        storage_release(w->storage, m->ids + m->id_next + want, kept - want);
        kept = want;
    }
    if (m->id_next)
        memmove(m->ids, m->ids + m->id_next, kept * sizeof(*m->ids));
    m->id_next = 0;
    m->id_count = kept;
    if (!want && !BRIDGE_CUT(none_short))
        return (0);
    m->id_count += storage_reserve(w->storage, m->range,
        m->ids + kept, want - kept);
    storage_note_ids(m, w->ticks, m->id_count - kept);
    m->ids_short = (m->id_count < want) & fit;
    return (m->ids_short);
}

void block_hand_out(bridge_world_t *w)
{
    module_t *m = w->work;
    uint32_t from;

    while (m) {
        storage_hand_out(w->storage, m->ids, m->id_next);
        from = m->lent * !BRIDGE_CUT(lent_early);
        if (m->lender)
            storage_hand_out(w->storage, m->lender->ids + from,
                m->lender->id_next - from);
        m = m->next_work;
    }
}

static void write_caps(bridge_header_t *h, const bridge_world_t *w,
    const module_t *m)
{
    h->abi = BRIDGE_ABI;
    h->size = m->split > 1 ? BRIDGE_HEADER_SPLIT : (uint32_t)sizeof(*h);
    ((bridge_slice_t *)(m->priv + BRIDGE_SLICE_AT))->slices = m->split > 1;
    h->kept = h->column_base + 4u * h->types * h->tables;
    h->rows = w->directory;
    h->blocks = w->directory + 4u * h->tables;
    h->stride = h->kept + 4u * h->types;
    h->write = h->stride + 4u * h->types;
    h->kind = h->write + 4u * h->types;
    h->lists = h->kind + 4u * h->types;
    h->owned = h->lists + 4u * h->types;
    h->arena_lo = w->arena;
    h->arena_hi = w->arena + w->arena_len;
    h->heap_lo = w->heap_at;
    h->heap_hi = w->heap_at + w->heap_len;
    h->entities = w->entities;
}

static void write_owned(bridge_header_t *h, const module_t *m)
{
    uint32_t count = m->own_count < BRIDGE_OWNED_CAP ? m->own_count
        : BRIDGE_OWNED_CAP;
    uint32_t *owned = (uint32_t *)(m->priv + h->owned);
    uint64_t end = (uint64_t)sizeof(bridge_query_t) * m->system_count
        + (uint64_t)sizeof(bridge_list_t) * m->observer_count
        + 4ull * h->types * h->tables + 20ull * h->types + 4u + 8u * count;
    uint32_t i = 0;

    if (end > m->spans_len)
        return;
    owned[0] = count;
    while (i < count) {
        owned[1u + 2u * i] = m->owned[i].at;
        owned[2u + 2u * i] = m->owned[i].len;
        i++;
    }
}

int block_write_header(bridge_world_t *w, module_t *m)
{
    bridge_header_t *h = (bridge_header_t *)m->priv;
    uint32_t queries = (uint32_t)sizeof(bridge_query_t) * m->system_count;
    uint32_t lists = (uint32_t)sizeof(bridge_list_t) * m->observer_count;

    h->scratch = m->scratch;
    h->scratch_len = m->scratch_len;
    h->ring = m->ring;
    h->ring_len = m->ring_len;
    h->queries = m->spans;
    h->observers = m->spans + queries;
    h->column_base = h->observers + lists;
    h->types = m->declared_count;
    h->tables = storage_count_tables(w->storage);
    h->entity_index = block_get_offset(w, w->index);
    write_caps(h, w, m);
    write_owned(h, m);
    block_write_room(m);
    return (h->entity_index == 0);
}
