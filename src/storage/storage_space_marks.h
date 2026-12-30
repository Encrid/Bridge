/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_SPACE_MARKS_H
    #define BRIDGE_SRC_STORAGE_SPACE_MARKS_H

    #include <string.h>

    #include "storage_inside.h"
    #include "storage_page.h"

constexpr uint32_t SHARE_CHUNK = 64;
constexpr uint32_t HEAP_TAIL = UINT32_MAX;

typedef struct heap_mark {
    uint32_t count;
    uint32_t edits;
    uint32_t born;
    uint32_t tail;
    heap_block_t *blocks;
    uint32_t *ticks;
    uint32_t *gaps;
} heap_mark_t;

typedef struct share_mark {
    uint64_t sum;
    uint32_t born;
    uint32_t *ticks;
    uint8_t *bytes;
} share_mark_t;

static inline bool is_same_block(const heap_block_t *a, const heap_block_t *b)
{
    return (a->at == b->at && a->len == b->len && a->owner == b->owner
        && a->type == b->type);
}

static inline bool holds_blocks(const heap_mark_t *c, const storage_t *r)
{
    bool same = c->count == r->w->heap.count;

    for (uint32_t i = 0; i < c->count * same; i++)
        same = !memcmp(&c->blocks[i], &r->w->heap.blocks[i],
            sizeof(*c->blocks));
    return (same);
}

static inline uint32_t share_use(uint32_t i, const uint32_t *head,
    const uint32_t *range)
{
    if (i + 1u < head[1])
        return (range[1]);
    if (i + 1u == head[1])
        return (head[2] - range[0]);
    return (0);
}

static inline uint32_t module_use(const module_t *m, uint32_t i)
{
    const uint32_t head[3] = { m->own_count, m->own_next, m->arena_at };
    const uint32_t range[2] = { m->owned[i].at, m->owned[i].len };

    return (share_use(i, head, range));
}

bool storage_mark_heap(storage_t *r, uint32_t tick);

bool storage_mark_shares(storage_t *r, uint32_t tick);

void storage_drop_space_marks(storage_t *r);

#endif
