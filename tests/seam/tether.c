/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static void say_refs(host_t *h, const char *when)
{
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    (void)bridge_usage(h->w, &used, &most);
    printf("references %s: %lld, most %lld\n", when,
        (long long)used.references, (long long)most.references);
}

static const char *pick_file(host_t *h)
{
    if (!strcmp(h->arg, "short"))
        h->cfg.budget.references = 15;
    else if (strcmp(h->arg, "none") && strcmp(h->arg, "tether-keep"))
        h->cfg.budget.references = 35;
    if (!strcmp(h->arg, "tables"))
        h->cfg.budget.tables = 4;
    if (!strcmp(h->arg, "short") || !strcmp(h->arg, "none")
        || !strcmp(h->arg, "tables"))
        return ("tether");
    return (h->arg);
}

void test_tether(host_t *h)
{
    const char *file = pick_file(h);
    bridge_artifact_t a;

    if (host_open(h))
        return;
    test_state_guarded_minting(&a, "tether:tether@0.1.0", file);
    host_load(h, &a);
    host_run_frames(h, 1);
    say_refs(h, "first");
    host_run_frames(h, 3);
    say_refs(h, "last");
    host_unload(h, "tether:tether@0.1.0");
    say_refs(h, "unloaded");
    host_close(h);
}
