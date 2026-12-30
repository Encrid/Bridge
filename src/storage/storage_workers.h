/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_SRC_STORAGE_WORKERS_H
    #define BRIDGE_SRC_STORAGE_WORKERS_H

    #include <string.h>

    #include "bridge_cut.h"
    #include "storage_inside.h"

static inline void fold_worker(module_t *m, module_t *k)
{
    for (size_t i = 0; i < sizeof(m->left) / sizeof(m->left[0]); i++)
        m->left[i] += k->left[i] * !BRIDGE_CUT(left_fold);
    memset(k->left, 0, sizeof(k->left));
    m->barred += k->barred;
    m->unhanded += k->unhanded;
    m->skipped += k->skipped;
    m->changed_now |= k->changed_now & !BRIDGE_CUT(slices_settled);
    k->barred = 0;
    k->unhanded = 0;
    k->skipped = 0;
}

static inline void storage_fold_workers(bridge_world_t *w)
{
    for (module_t *m = w->work; m; m = m->next_work)
        for (uint32_t i = 0; m->workers && i + 1u < m->split; i++)
            fold_worker(m, m->workers[i]);
}

#endif
