/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage.h"
#include "storage_marks.h"
#include "storage_page.h"

static void age_list(uint32_t *stamps, size_t count, uint32_t now)
{
    for (size_t i = 0; stamps && i < count; i++)
        if (now - stamps[i] > STAMP_AGE)
            stamps[i] = now - STAMP_AGE;
}

static void age_systems(const bridge_world_t *w)
{
    bridge_system_t *s;

    for (uint32_t i = 0; i < w->system_count; i++) {
        s = w->systems[i];
        if ((w->ticks - s->seen > STAMP_AGE) & !BRIDGE_CUT(systems_age))
            s->seen = w->ticks - STAMP_AGE - 1;
    }
}

static void age_all(storage_t *r)
{
    uint32_t now = r->w->ticks;
    size_t tables = (size_t)r->table_room + 1;
    size_t pages = r->w->entities / STAMP_PAGE + 1u;

    storage_drop_row_marks(r);
    age_systems(r->w);
    age_list(r->stamps, tables * r->type_room, now);
    age_list(r->row_stamps, tables, now);
    age_list(r->page_stamps, pages, now);
    age_list(r->head_stamps, pages, now);
    age_list(r->cell_stamps, 2u * (size_t)r->type_room, now);
    age_list(r->item_stamps, (size_t)r->type_room + 1u, now);
    age_list(r->ref_stamps, (size_t)r->w->references + 1u, now);
}

void storage_tick(storage_t *r)
{
    r->w->ticks++;
    if (!(r->w->ticks % AGE_STEP) & !BRIDGE_CUT(stamps_age))
        age_all(r);
}
