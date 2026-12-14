/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "cases.h"

static void say_split(host_t *h)
{
    bridge_module_info_t modules[4];
    bridge_system_row_t rows[8];
    int n = bridge_list_modules(h->w, modules, 4);

    for (int i = 0; i < n && i < 4; i++)
        printf("module %s split %u\n", modules[i].identity,
            modules[i].split);
    n = bridge_list_systems(h->w, rows, 8);
    for (int i = 0; i < n && i < 8; i++)
        printf("system %s slices %u\n", rows[i].name, rows[i].slices);
}

void test_list_split(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.threads = 4;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (host_open(h))
        return;
    test_state_guarded(&a, "sliced:sliced@0.1.0", "sliced");
    a.cfg.split = (uint8_t)atoi(h->arg);
    a.cfg.spawns = 16;
    host_load(h, &a);
    say_split(h);
    host_close(h);
}
