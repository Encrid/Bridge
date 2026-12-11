/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

void test_skip_init(host_t *h)
{
    if (host_open(h))
        return;
    test_load_guarded_minting(h, "game:twostep@0.1.0", "twostep");
    test_load_guarded_minting(h, "game:badobs@0.1.0", h->arg);
    host_run_frames(h, 1);
    test_say_modules(h);
    host_close(h);
}

void test_refuse_load(host_t *h)
{
    if (host_open(h))
        return;
    test_load_guarded_minting(h, "game:badterm@0.1.0", h->arg);
    test_load_guarded_minting(h, "game:fp@0.1.0", "fp");
    test_say_modules(h);
    host_close(h);
}

static void fail_always(host_t *h, enum bridge_on_error on_error)
{
    const char *flaky = strchr(h->arg, ' ') + 1;
    char first[32];
    bridge_artifact_t a;

    snprintf(first, sizeof(first), "%.*s", (int)(flaky - 1 - h->arg), h->arg);
    test_load_guarded_minting(h, "game:twostep@0.1.0", first);
    test_state_guarded_minting(&a, "test:flaky@0.1.0", flaky);
    a.cfg.spawns = BRIDGE_NONE;
    a.cfg.on_error = on_error;
    host_load(h, &a);
    host_run_frames(h, 5);
    test_say_modules(h);
    printf("spawned by the stopped %d\n",
        bridge_spawn(h->w, "test:flaky@0.1.0", (uint64_t[1]){}, 1));
}

void test_reach_budget(host_t *h)
{
    if (host_open(h))
        return;
    fail_always(h, BRIDGE_SKIP);
    host_close(h);
}

void test_stop_by_failing(host_t *h)
{
    if (host_open(h))
        return;
    printf("placed with no range %d\n",
        bridge_spawn_at(h->w, (uint64_t[1]){ 1ull << 32 | 5 }, 1));
    fail_always(h, BRIDGE_FAIL);
    printf("placed by the stopped %d %d\n",
        bridge_spawn_at(h->w, (uint64_t[1]){ 1ull << 32 | 5 }, 1),
        bridge_spawn_in(h->w, 0, (uint64_t[1]){}, 1));
    host_unload(h, "game:twostep@0.1.0");
    host_close(h);
}

void test_reload_while_stopped(host_t *h)
{
    bridge_artifact_t a;

    if (host_open(h))
        return;
    test_state_ticker(&a, "game:ticker@0.1.0", "ticker");
    host_load(h, &a);
    fail_always(h, BRIDGE_FAIL);
    test_state_ticker(&a, "game:ticker@0.2.0", "ticker");
    host_reload(h, &a);
    test_say_modules(h);
    host_close(h);
}
