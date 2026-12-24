/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "storage_marks.h"
#include "storage_space_marks.h"

static uint64_t mix(uint64_t sum, uint64_t v)
{
    return ((sum ^ v) * 1099511628211ull);
}

static uint64_t get_share_sum(const bridge_world_t *w)
{
    uint64_t sum = 1469598103934665603ull;

    for (const module_t *m = w->modules; m; m = m->next) {
        sum = mix(sum, (uint64_t)m->own_count << 32 | m->own_next);
        sum = mix(sum, (uint64_t)m->arena_at << 32 | m->arena_left);
        for (uint32_t i = 0; i < m->own_count; i++)
            sum = mix(sum, (uint64_t)m->owned[i].at << 32
                | m->owned[i].len);
    }
    return (mix(sum, 1));
}

static void compare_range(const storage_t *r, const range_t *range,
    uint32_t use, uint32_t tick)
{
    share_mark_t *s = r->share_mark;
    uint32_t off = range->at - r->w->arena;
    uint32_t n;

    for (uint32_t k = 0; k < use; k += SHARE_CHUNK) {
        n = use - k < SHARE_CHUNK ? use - k : SHARE_CHUNK;
        if (!memcmp(s->bytes + off + k, r->w->shared + range->at + k, n))
            continue;
        memcpy(s->bytes + off + k, r->w->shared + range->at + k, n);
        s->ticks[(off + k) / SHARE_CHUNK] = tick;
    }
}

static share_mark_t *make_share_mark(const bridge_world_t *w)
{
    uint64_t head = mark_align(sizeof(share_mark_t));
    uint64_t ticks = mark_align(4ull * (w->arena_space.len / SHARE_CHUNK
        + 1u));
    share_mark_t *s = calloc(1, (size_t)(head + ticks
        + w->arena_space.len + 1u));

    if (!s)
        return (nullptr);
    s->ticks = (uint32_t *)(void *)((uint8_t *)s + head);
    s->bytes = (uint8_t *)s->ticks + ticks;
    return (s);
}

bool storage_mark_shares(storage_t *r, uint32_t tick)
{
    uint64_t sum = get_share_sum(r->w);
    bool fresh = !r->share_mark;

    if (fresh)
        r->share_mark = make_share_mark(r->w);
    if (!r->share_mark)
        return (false);
    if (fresh || sum != r->share_mark->sum)
        r->share_mark->born = tick;
    r->share_mark->sum = sum;
    for (const module_t *m = r->w->modules; m; m = m->next) {
        for (uint32_t i = 0; i < m->own_count; i++)
            compare_range(r, &m->owned[i], module_use(m, i), tick);
    }
    return (true);
}
