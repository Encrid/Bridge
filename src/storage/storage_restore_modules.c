/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_cut.h"
#include "storage.h"
#include "storage_read.h"

static void read_module(storage_t *r, image_in_t *in, module_t *m)
{
    static const uint8_t WIDE[6] = { 0, 0, 1, 1, 0, 0 };
    uint64_t v[6];

    for (uint32_t i = 0; i < 6; i++)
        v[i] = WIDE[i] ? image_u64(in) : image_u32(in);
    if (!image_check(in, !(v[0] & ~29u) && v[1] == m->renewed
        && v[3] <= INT64_MAX && v[4] <= m->id_room && v[5] <= v[4]
        && (!v[5] || !m->main || BRIDGE_CUT(worker_given)),
        "a module breaks a rule of the modules"))
        return;
    storage_restore_ids(r, in, m, v);
    storage_restore_queue(r, m, in);
    if (!in->write)
        return;
    m->working = v[0] & 1u;
    m->stopped = (int)(v[0] >> 2 & 1u);
    m->ids_short = (int)(v[0] >> 3 & 1u);
    m->changed_now = (int)(v[0] >> 4 & 1u);
    m->turn = v[2];
    m->failures = (int64_t)v[3];
}

void storage_restore_modules(storage_t *r, image_in_t *in)
{
    for (module_t *m = r->w->modules; m && !in->why; m = m->next) {
        read_module(r, in, m);
        for (uint32_t i = 0; m->workers && i + 1u < m->split; i++)
            read_module(r, in, m->workers[i]);
    }
}
