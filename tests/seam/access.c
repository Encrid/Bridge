/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

void test_set_access(host_t *h)
{
    h->cfg.backend_count = 1;
    h->sink = host_print_record;
}

void test_access(host_t *h)
{
    char file[32] = "";
    char validate[8] = "";
    bridge_artifact_t a;

    if (sscanf(h->arg, "%31s %7s", file, validate) != 2)
        return;
    h->cfg.validate = strcmp(validate, "on") ? BRIDGE_FALSE : BRIDGE_TRUE;
    h->cfg.budget.direct_indexed = 1;
    if (host_open(h))
        return;
    host_state_guarded(&a, "pass:trespass@0.1.0", file);
    a.cfg.spawns = 4;
    host_load(h, &a);
    host_run_frames(h, 1);
    host_close(h);
}
