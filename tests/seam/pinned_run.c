/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static void say_pins(const test_counts_t *c)
{
    printf("pinned system: %u of its %u calls were on the thread that "
        "loaded it\n", c->pins_here, c->pins);
}

void test_pin_run(host_t *h)
{
    const test_counts_t *c = test_get_counts(h);
    bridge_artifact_t a;
    bool run = !strcmp(h->arg, "run");

    h->cfg.threads = 4;
    if (host_open(h))
        return;
    host_state_built(&a, "test:sleep1@0.1.0", SLEEP1_PATH);
    a.cfg.pinned = BRIDGE_TRUE;
    host_load(h, &a);
    test_load_built(h, "test:sleep2@0.1.0", SLEEP2_PATH, BRIDGE_NONE);
    host_state_built(&a, "test:pinned@0.1.0",
        run ? PINNED_RUN_PATH : PINNED_PATH);
    host_load(h, &a);
    host_run_frames_unsaid(h->w, 3);
    printf("the others used %u thread(s)\n", test_count_threads(c));
    say_pins(c);
    host_close(h);
}

void test_pin_split(host_t *h)
{
    const test_counts_t *c = test_get_counts(h);
    bridge_artifact_t a;

    h->cfg.threads = 4;
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (host_open(h))
        return;
    host_state_built(&a, "test:sleep1@0.1.0", SLEEP1_PATH);
    a.cfg.pinned = BRIDGE_TRUE;
    host_load(h, &a);
    test_state_guarded(&a, "sliced:sliced@0.1.0", h->arg);
    a.cfg.split = 3;
    a.cfg.spawns = 16;
    host_load(h, &a);
    host_run_frames_unsaid(h->w, 3);
    say_pins(c);
    host_close(h);
}
