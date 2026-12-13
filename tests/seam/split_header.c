/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "cases.h"

void test_split_header(host_t *h)
{
    bridge_artifact_t a;
    char name[32] = {};
    const char *gap = strchr(h->arg, ' ');
    size_t len = gap ? (size_t)(gap - h->arg) : 0;

    if (host_open(h) || len >= sizeof(name))
        return;
    memcpy(name, h->arg, len);
    if (!strcmp(name, "plain"))
        test_state_plain(&a, "laid:laid@0.1.0", "laid");
    else
        test_state_guarded(&a, "laid:laid@0.1.0", name);
    a.cfg.split = (uint8_t)atoi(gap + 1);
    host_load(h, &a);
    host_run_frames(h, 1);
    host_close(h);
}
