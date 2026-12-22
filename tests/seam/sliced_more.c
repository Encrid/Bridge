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

static atomic_uint begins;
static atomic_uint ends;

static void hear_where(void *ud, const bridge_record_t *r)
{
    if (r->len != 5 || memcmp(r->text, "where", 5)) {
        host_print_record(ud, r);
        return;
    }
    printf("where: slice %u %s thread\n", r->arg[0],
        r->arg[1] == host_get_thread_id() ? "same" : "other");
}

void test_set_where(host_t *h)
{
    h->sink = hear_where;
    h->ud = nullptr;
}

static void open_sliced(host_t *h, const char *file, uint8_t split)
{
    bridge_artifact_t a;

    h->cfg.threads = 4;
    h->cfg.profile = BRIDGE_TRUE;
    if (host_open(h))
        return;
    test_state_guarded(&a, "sliced:sliced@0.1.0", file);
    a.cfg.split = split;
    a.cfg.spawns = 16;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    host_load(h, &a);
}

static uint32_t find_walk(host_t *h)
{
    bridge_system_row_t rows[8];
    int n = bridge_list_systems(h->w, rows, 8);

    for (int i = 0; i < n && i < 8; i++)
        if (!strcmp(rows[i].name, "walk"))
            return ((uint32_t)i);
    return (UINT32_MAX);
}

void test_switch_sliced(host_t *h)
{
    open_sliced(h, "sliced", 3);
    if (!h->w)
        return;
    printf("switched %d\n", bridge_set_system(h->w, find_walk(h),
        !strcmp(h->arg, "on")));
    host_run_frames(h, 3);
    host_close(h);
}

static void hear_trace(void *ud, const bridge_trace_t *t)
{
    (void)ud;
    if (t->barrier || !strstr(t->name, ":walk"))
        return;
    if (t->step == BRIDGE_TRACE_BEGIN)
        atomic_fetch_add(&begins, 1);
    else
        atomic_fetch_add(&ends, 1);
}

static void say_walk_calls(host_t *h)
{
    bridge_profile_row_t rows[8];
    int n = bridge_profile(h->w, rows, 8);

    for (int i = 0; i < n && i < 8; i++)
        if (strstr(rows[i].name, ":walk"))
            printf("walk calls %llu\n", (unsigned long long)rows[i].calls);
}

void test_trace_sliced(host_t *h)
{
    atomic_store(&begins, 0);
    atomic_store(&ends, 0);
    open_sliced(h, "sliced", (uint8_t)atoi(h->arg));
    if (!h->w)
        return;
    printf("set %d\n", bridge_set_trace(h->w, hear_trace, nullptr));
    host_run_frames(h, 3);
    printf("walk traced: %u begins, %u ends\n", atomic_load(&begins),
        atomic_load(&ends));
    say_walk_calls(h);
    host_close(h);
}

void test_reload_sliced(host_t *h)
{
    bridge_artifact_t a;

    open_sliced(h, "sliced", 3);
    if (!h->w)
        return;
    host_run_frames(h, 1);
    test_state_guarded(&a, "sliced:sliced@0.1.0", h->arg);
    a.cfg.split = 3;
    a.cfg.spawns = 16;
    a.cfg.reloadable = BRIDGE_TRUE;
    a.cfg.hot_reload = BRIDGE_TRUE;
    printf("reloaded %d\n", bridge_reload(h->w, &a, 1));
    host_run_frames(h, 1);
    host_close(h);
}
