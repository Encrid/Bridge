/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const char SACK[] = "sack:sack@0.1.0";

static void say_heap(host_t *h, const char *when)
{
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    (void)bridge_usage(h->w, &used, &most);
    printf("heap %s: %lld, most %lld\n", when, (long long)used.heap,
        (long long)most.heap);
}

static bool is_reload(const char *arg)
{
    return (!strcmp(arg, "sack-short") || !strcmp(arg, "sack-flat")
        || !strcmp(arg, "sack-other") || !strcmp(arg, "sack-wide")
        || !strcmp(arg, "sack-turn"));
}

static void state_sack(bridge_artifact_t *a, const char *file,
    const char *arg)
{
    test_state_guarded(a, SACK, file);
    a->cfg.spawns = 8;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    if (!strcmp(arg, "sack-queue"))
        a->cfg.changes = 512;
}

static void reload_sack(host_t *h, bridge_artifact_t *a)
{
    state_sack(a, h->arg, h->arg);
    host_reload(h, a);
    host_run_frames(h, 1);
}

void test_hold_sack(host_t *h)
{
    bool reloads = is_reload(h->arg);
    bridge_artifact_t a;

    h->cfg.budget.heap = 4096;
    if (host_open(h))
        return;
    state_sack(&a, reloads ? "sack" : h->arg, h->arg);
    host_load(h, &a);
    host_run_frames(h, 3);
    say_heap(h, "at three");
    test_say_rooms(h);
    host_run_frames(h, 2);
    say_heap(h, "at five");
    if (reloads)
        reload_sack(h, &a);
    host_unload(h, SACK);
    host_run_frames(h, 1);
    say_heap(h, "after the unload");
    host_close(h);
}
