/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cases.h"

static bool has_bag(host_t *h, uint32_t since)
{
    bridge_changed_t c[16];
    uint32_t bag = test_find_type(h, "bag:Bag");
    int n = bridge_read_changes(h->w, since, c, 16);

    for (int i = 0; i < n && i < 16; i++) {
        if (c[i].table && c[i].type == bag)
            return (true);
    }
    return (false);
}

void test_resize_changes(host_t *h)
{
    bridge_artifact_t a;
    uint32_t since;

    h->cfg.budget.heap = 4096;
    h->cfg.track_changes = BRIDGE_TRUE;
    if (host_open(h))
        return;
    test_state_guarded(&a, "bag:bag@0.1.0", h->arg);
    a.cfg.spawns = 8;
    host_load(h, &a);
    host_run_frames(h, 1);
    since = (uint32_t)bridge_read_tick(h->w);
    host_run_frames(h, 1);
    printf("the frame of the resize changed bag:Bag: %s\n",
        has_bag(h, since) ? "yes" : "no");
    host_close(h);
}
