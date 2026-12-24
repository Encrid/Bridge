/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"

static char heard[256];
static atomic_uint heard_len;
static uint32_t caller;
static atomic_uint on_caller;
static atomic_uint off_caller;

static void hear_steps(void *ud, const bridge_trace_t *t)
{
    unsigned at = atomic_fetch_add(&heard_len, 1);
    char kind = t->barrier ? 'b' : 's';

    if (t->barrier)
        atomic_fetch_add(host_get_thread_id() == caller ? &on_caller
            : &off_caller, 1);

    if (t->observer)
        kind = 'o';
    if (t->barrier && (t->name_len != 7 || memcmp(t->name, "barrier", 7)))
        kind = '?';
    if (ud)
        kind = '?';
    if (at < sizeof(heard) - 1)
        heard[at] = t->step == BRIDGE_TRACE_BEGIN ? (char)(kind - 32) : kind;
}

static void say_steps(const char *what, int frame)
{
    unsigned len = atomic_exchange(&heard_len, 0);

    if (len > sizeof(heard) - 1)
        len = sizeof(heard) - 1;
    printf("%s %d: %.*s|\n", what, frame, (int)len, heard);
}

static void write_one(host_t *h)
{
    bridge_edit_t e = { BRIDGE_EDIT_DESTROY, 0, 0, nullptr };

    printf("spawned %d\n", bridge_spawn(h->w, "alone:alone@0.1.0", &e.id, 1));
    printf("wrote %d\n", bridge_write(h->w, "alone:alone@0.1.0", &e, 1));
    say_steps("write", 1);
}

static void switch_make_off(host_t *h)
{
    bridge_system_row_t rows[8];
    int n = bridge_list_systems(h->w, rows, 8);

    for (int i = 0; i < n && i < 8; i++) {
        if (!strcmp(rows[i].name, "make"))
            printf("make off %d\n", bridge_set_system(h->w, (uint32_t)i,
                false));
    }
}

void test_trace_barriers(host_t *h)
{
    bool off = !strcmp(h->arg, "off");
    size_t len = strcspn(h->arg, "+");
    char file[32] = {};
    bridge_artifact_t a;

    atomic_store(&heard_len, 0);
    memcpy(file, h->arg, len < sizeof(file) ? len : sizeof(file) - 1);
    if (host_open(h))
        return;
    test_state_guarded(&a, "alone:alone@0.1.0", off ? "alone-shared" : file);
    a.cfg.spawns = 4;
    host_load(h, &a);
    if (h->arg[len] == '+')
        switch_make_off(h);
    printf("set %d\n", bridge_set_trace(h->w, hear_steps, nullptr));
    if (off)
        printf("off %d\n", bridge_set_trace(h->w, nullptr, nullptr));
    for (int frame = 1; frame <= 4; frame++) {
        host_run_frames(h, 1);
        say_steps("frame", frame);
    }
    write_one(h);
    host_close(h);
}

static void set_steps(host_t *h, bool off)
{
    printf("set %d\n", bridge_set_trace(h->w, hear_steps, nullptr));
    if (off)
        printf("off %d\n", bridge_set_trace(h->w, nullptr, nullptr));
}

void test_trace_seams(host_t *h)
{
    bool off = !strcmp(h->arg, "off");
    bridge_artifact_t a;

    atomic_store(&heard_len, 0);
    if (host_open(h))
        return;
    set_steps(h, off);
    test_state_guarded(&a, "alone:alone@0.1.0", "alone-shared");
    a.cfg.spawns = 4;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
    say_steps("load", 1);
    host_reload(h, &a);
    say_steps("reload", 1);
    host_unload(h, "alone:alone@0.1.0");
    say_steps("unload", 1);
    host_close(h);
}

void test_trace_passes(host_t *h)
{
    bridge_artifact_t a;
    unsigned len;
    unsigned spans = 0;

    h->cfg.observer_passes = (uint32_t)atoi(h->arg);
    atomic_store(&heard_len, 0);
    if (host_open(h))
        return;
    test_state_guarded(&a, "game:chain@0.1.0", "chain");
    host_load(h, &a);
    set_steps(h, false);
    (void)bridge_run_phase(h->w, "update");
    len = atomic_load(&heard_len);
    for (unsigned i = 0; i < len && i < sizeof(heard) - 1; i++)
        spans += heard[i] == 'B';
    say_steps("call", 1);
    printf("barrier spans %u\n", spans);
    host_close(h);
}

void test_trace_threads(host_t *h)
{
    test_elsewhere_t e = {};
    bridge_artifact_t a;

    h->cfg.threads = 4;
    if (host_open(h))
        return;
    test_state_guarded(&a, "alone:alone@0.1.0", "alone-shared");
    a.cfg.spawns = 4;
    host_load(h, &a);
    caller = host_get_thread_id();
    atomic_store(&on_caller, 0);
    atomic_store(&off_caller, 0);
    set_steps(h, false);
    if (!strcmp(h->arg, "elsewhere")) {
        test_start_elsewhere(&e, h->w, 4);
        test_join_elsewhere(&e);
    } else {
        host_run_frames(h, 4);
    }
    printf("barrier steps on the main thread %u, on another %u\n",
        atomic_load(&on_caller), atomic_load(&off_caller));
    host_close(h);
}
