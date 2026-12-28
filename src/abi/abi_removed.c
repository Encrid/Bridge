/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "abi_subscribe.h"
#include "bridge_cut.h"

static uint32_t get_mask_bytes(uint32_t terms)
{
    return ((terms + 63u) / 64u * 8u);
}

int abi_room_removed(subscribing_t *g)
{
    bridge_system_t *s = g->s;
    uint64_t size = get_mask_bytes(g->count);

    if (!(g->events & BRIDGE_ON_LEAVE))
        return (0);
    for (uint32_t i = 0; i < g->count; i++) {
        s->term[i].size = s->term[i].touches ? s->term[i].touches->size : 0;
        size += (s->term[i].size + 7ull) & ~7ull;
    }
    s->pending_room = (uint32_t)(g->m->spans_len / (sizeof(bridge_trigger_t)
        + size * !BRIDGE_CUT(removed_room)));
    s->removed_size = size;
    s->removed = calloc(s->pending_room + 1, size);
    if (s->removed)
        return (0);
    return (abi_refuse(g->m, "out of memory: there was none for the removed "
        "values of observer '%s'", g->name));
}

static void write_olds(const bridge_system_t *s, uint8_t *at,
    const uint32_t *olds)
{
    uint64_t put = get_mask_bytes(s->terms);
    uint32_t size;

    for (uint32_t i = 0; i < s->terms; i++) {
        size = s->term[i].size;
        if (olds[i])
            memcpy(at + put, s->m->w->shared + olds[i], size);
        at[i / 8] |= (uint8_t)((olds[i] != 0) << (i % 8));
        put += (size + 7ull) & ~7ull;
    }
}

void abi_keep_removed(bridge_system_t *s, uint32_t k, const uint32_t *olds,
    bool fresh)
{
    uint8_t *at;

    if (!s->removed_size)
        return;
    at = s->removed + (size_t)k * s->removed_size;
    memset(at, 0, (size_t)fresh * s->removed_size);
    if (olds)
        write_olds(s, at, olds);
}
