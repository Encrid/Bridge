/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage_check_made.h"

static bool is_free(const storage_t *r, const module_t *m, uint64_t made)
{
    const bridge_entity_t *p = &r->index[(uint32_t)made];
    uint32_t j = 0;
    bool held;
    bool other;

    while (j < m->id_next && m->ids[j] != made)
        j++;
    held = j < m->id_next;
    held |= BRIDGE_CUT(clone_refilled);
    other = p->row != BLOCKED * held;
    other |= p->table != 0;
    other |= p->generation != (uint32_t)(made >> 32);
    return (!other);
}

bool storage_mark_made(storage_t *r, const module_t *m, const uint8_t *queued,
    bool undo)
{
    bridge_entity_t *p;
    uint64_t made;
    change_t ch;
    bool fit = true;

    memcpy(&ch, queued, sizeof(ch));
    for (uint32_t i = 0; i < ch.size / 16u; i++) {
        memcpy(&made, queued + sizeof(ch) + 16u * i + 8u, 8);
        p = &r->index[(uint32_t)made];
        if (undo)
            p->row = p->row == MADE ? 0 : p->row;
        else if (is_free(r, m, made))
            p->row = MADE;
        else
            fit = false;
    }
    return (fit);
}
