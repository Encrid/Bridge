/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "storage.h"
#include "storage_reach.h"
#include "storage_read.h"

void storage_rebuild_index(storage_t *r)
{
    const bridge_entity_t *p;
    bridge_entity_t *shown = r->w->index;

    memset(shown, 0, sizeof(*shown) * r->w->entities);
    for (uint32_t e = 1; e < r->high; e++) {
        p = &r->index[e];
        if (p->table == DEAD || (!p->table && p->row == HELD))
            shown[e] = (bridge_entity_t){ 0, 0, p->generation > 1u ? DEAD
                : 0 };
        else
            shown[e] = (bridge_entity_t){ p->table, p->row, p->generation };
    }
    for (uint32_t slot = 0; slot < r->direct_room; slot++)
        memcpy(get_shown(r, slot), get_given(r, slot), 8u * r->bit_words);
}

void storage_rebuild_terms(storage_t *r)
{
    storage_terms_t *s;

    for (uint32_t i = 0; i < r->system_count; i++) {
        s = r->systems[i];
        s->filled = 0;
        memset(s->pos, 0, 4u * ((size_t)r->table_room + 2u));
        for (uint32_t k = 0; k < s->matched; k++)
            s->pos[s->list[k]] = k + 1u;
    }
}

void storage_rebuild_directory(storage_t *r)
{
    uint32_t *rows = (uint32_t *)(void *)(r->w->shared + r->w->directory);
    uint32_t *blocks = rows + r->table_room + 1;
    table_t *tab;

    for (uint32_t t = 0; t <= r->table_room; t++) {
        tab = &r->tables[t];
        rows[t] = tab->rows;
        blocks[t] = tab->block;
        tab->touched = false;
        tab->reshaped = false;
        tab->incoming = 0;
        tab->sized = false;
        storage_note_filled(r, t);
    }
}
