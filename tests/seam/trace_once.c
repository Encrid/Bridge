/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>

#include "cases.h"

static atomic_uint inside;
static atomic_uint most;
static atomic_uint begun;

static void hear_at_once([[maybe_unused]] void *ud, const bridge_trace_t *t)
{
    unsigned now;
    unsigned seen;

    if (t->barrier)
        return;
    if (t->step == BRIDGE_TRACE_END) {
        atomic_fetch_sub(&inside, 1);
        return;
    }
    atomic_fetch_add(&begun, 1);
    now = atomic_fetch_add(&inside, 1) + 1;
    seen = atomic_load(&most);
    while (now > seen && !atomic_compare_exchange_weak(&most, &seen, now))
        continue;
}

void test_trace_at_once(host_t *h)
{
    atomic_store(&inside, 0);
    atomic_store(&most, 0);
    atomic_store(&begun, 0);
    h->cfg.threads = (uint32_t)strtoul(h->arg, nullptr, 10);
    if (host_open(h))
        return;
    test_load_built(h, "test:sleep1@0.1.0", SLEEP1_PATH, BRIDGE_NONE);
    test_load_built(h, "test:sleep2@0.1.0", SLEEP2_PATH, BRIDGE_NONE);
    printf("set %d\n", bridge_set_trace(h->w, hear_at_once, nullptr));
    (void)bridge_run_phase(h->w, "update");
    printf("traced on %u thread(s): %u begins, at most %u at once\n",
        h->cfg.threads, atomic_load(&begun), atomic_load(&most));
    host_close(h);
}
