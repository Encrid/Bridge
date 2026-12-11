/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "cases.h"

void test_follow(host_t *h)
{
    const char *full = strchr(h->arg, ':');
    bridge_artifact_t a;
    char file[64] = {};

    memcpy(file, h->arg, full ? (size_t)(full - h->arg) : strlen(h->arg));
    h->cfg.budget.references = 64;
    h->cfg.budget.sparse_sets = 2;
    h->cfg.budget.direct_indexed = 1;
    h->cfg.track_changes = BRIDGE_TRUE;
    if (host_open(h))
        return;
    test_state_guarded(&a, "follow:follow@0.1.0", file);
    a.cfg.spawns = 32;
    if (full)
        a.cfg.spans = (uint32_t)strtol(full + 1, nullptr, 10);
    host_load(h, &a);
    host_run_frames(h, 3);
    host_close(h);
}
