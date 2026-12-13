/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "cases.h"

static atomic_uint begins;
static atomic_uint ends;
static atomic_uint unpaired;
static atomic_uint walks;
static atomic_uint barriers;
static thread_local int depth;

static void hear_trace(void *ud, const bridge_trace_t *t)
{
    if (ud || t->observer)
        atomic_fetch_add(&unpaired, 1);
    if (t->barrier) {
        atomic_fetch_add(&barriers, t->step == BRIDGE_TRACE_BEGIN);
        return;
    }
    if (t->step == BRIDGE_TRACE_END) {
        atomic_fetch_add(&ends, 1);
        if (--depth)
            atomic_fetch_add(&unpaired, 1);
        return;
    }
    atomic_fetch_add(&begins, 1);
    if (depth++)
        atomic_fetch_add(&unpaired, 1);
    if (t->name_len == strlen(t->name) && strstr(t->name, ":walk"))
        atomic_fetch_add(&walks, 1);
}

void test_run_traced(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.budget.sparse_sets = 1;
    if (host_open(h))
        return;
    test_state_guarded(&a, "idle:idler@0.1.0", "idler");
    a.cfg.spawns = 4;
    host_load(h, &a);
    printf("set %d\n", bridge_set_trace(h->w, hear_trace, nullptr));
    host_run_frames(h, 4);
    printf("traced: %u begins, %u ends, %u unpaired, %u of walk\n",
        atomic_load(&begins), atomic_load(&ends), atomic_load(&unpaired),
        atomic_load(&walks));
    printf("barriers: %u\n", atomic_load(&barriers));
    printf("off %d\n", bridge_set_trace(h->w, nullptr, h));
    host_run_frames(h, 1);
    printf("after off: %u begins\n", atomic_load(&begins));
    printf("no world %d\n", bridge_set_trace(nullptr, hear_trace, nullptr));
    host_close(h);
}
