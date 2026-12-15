/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_read.h"

constexpr uint32_t BLOCKED = HELD - 1u;
constexpr uint32_t MADE = HELD - 2u;

static bool mark_ids(storage_t *r, const module_t *m, bool undo)
{
    bridge_entity_t *p;

    for (uint32_t i = 0; i < m->id_count; i++) {
        p = &r->index[(uint32_t)m->ids[i]];
        if (!undo && (p->table || p->row != HELD
            || p->generation != (uint32_t)(m->ids[i] >> 32)))
            return (false);
        p->row = undo ? HELD : BLOCKED;
    }
    return (true);
}

static bool is_made_fit(storage_t *r, const module_t *m,
    const uint8_t *pairs, uint32_t count)
{
    bridge_entity_t *p;
    uint64_t made;
    uint32_t j;

    for (uint32_t i = 0; i < count; i++) {
        memcpy(&made, pairs + 16u * i + 8u, 8);
        j = 0;
        while (j < m->id_next && m->ids[j] != made)
            j++;
        p = &r->index[(uint32_t)made];
        if (j == m->id_next || p->row != BLOCKED)
            return (false);
        p->row = MADE;
    }
    return (true);
}

static bool visit(storage_t *r, const module_t *m, uint32_t what)
{
    change_t ch;
    uint32_t at = 0;

    if (what != 1)
        return (mark_ids(r, m, what == 2));
    while (at < m->queue_len) {
        memcpy(&ch, m->queue + at, sizeof(ch));
        if (ch.op == CHANGE_CLONE && !is_made_fit(r, m, m->queue + at
            + sizeof(ch), ch.size / 16u))
            return (false);
        at += BRIDGE_CHANGE_BYTES(ch.size);
    }
    return (true);
}

static bool walk_modules(storage_t *r, uint32_t what)
{
    bool fit = true;

    for (const module_t *m = r->w->modules; m; m = m->next) {
        fit &= visit(r, m, what);
        for (uint32_t i = 0; m->workers && i + 1u < m->split; i++)
            fit &= visit(r, m->workers[i], what);
    }
    return (fit);
}

bool storage_check_queues(storage_t *r, image_in_t *in)
{
    if (!walk_modules(r, 0) || !walk_modules(r, 1))
        return (image_refuse(in, "a spawn block or a clone holds an id "
            "that its module does not hold"));
    (void)walk_modules(r, 2);
    return (true);
}
