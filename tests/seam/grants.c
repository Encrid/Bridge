/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

void test_share(host_t *h)
{
    const char *file = strchr(h->arg, ' ') + 1;
    const char *reads = strchr(file, ' ') + 1;
    char identity[64];
    char name[32];
    bridge_artifact_t a;

    snprintf(identity, sizeof(identity), "%.*s", (int)(file - 1 - h->arg),
        h->arg);
    snprintf(name, sizeof(name), "%.*s", (int)(reads - 1 - file), file);
    if (host_open(h))
        return;
    test_load_mover(h);
    test_state_reader_as(&a, identity, name);
    a.cfg.read_count = (uint32_t)strtol(reads, nullptr, 10);
    host_load(h, &a);
    host_run_frames(h, 3);
    host_close(h);
}
