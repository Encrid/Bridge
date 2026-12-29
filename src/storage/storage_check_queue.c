/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_check_made.h"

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

static bool visit(storage_t *r, const module_t *m, uint32_t what)
{
    change_t ch;
    bool fit = true;
    uint32_t at = 0;

    if (!(what & 1))
        return (mark_ids(r, m, what != 0));
    while (at < m->queue_len) {
        memcpy(&ch, m->queue + at, sizeof(ch));
        if (ch.op == CHANGE_CLONE)
            fit &= storage_mark_made(r, m, m->queue + at, what != 1);
        at += BRIDGE_CHANGE_BYTES(ch.size);
    }
    return (fit);
}

static bool walk_modules(storage_t *r, uint32_t what)
{
    bool workers = !BRIDGE_CUT(worker_taken);
    bool fit = true;

    for (const module_t *m = r->w->modules; m; m = m->next) {
        fit &= visit(r, m, what);
        for (uint32_t i = 0; m->workers && workers && i + 1u
            < m->split; i++)
            fit &= visit(r, m->workers[i], what);
    }
    return (fit);
}

static bool has_lost(const storage_t *r)
{
    uint32_t e = 1;

    while (e < r->high && (r->index[e].table || r->index[e].row != HELD))
        e++;
    return (e < r->high);
}

bool storage_check_queues(storage_t *r, image_in_t *in)
{
    if (!walk_modules(r, 0) || !walk_modules(r, 1))
        return (image_refuse(in, "a spawn block or a clone holds an id "
            "that its module does not hold"));
    if (has_lost(r))
        return (image_refuse(in, "an id is held, and no module holds it"));
    (void)walk_modules(r, 2);
    (void)walk_modules(r, 3);
    return (true);
}
