/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static void say_ids(const char *what, int result, const uint64_t *ids,
    uint32_t count)
{
    printf("%s %d:", what, result);
    for (uint32_t i = 0; !result && i < count; i++)
        printf(" %u/%u", (uint32_t)ids[i], (uint32_t)(ids[i] >> 32));
    printf("\n");
}

static void state_terms(bridge_artifact_t *a, const char *identity)
{
    test_state_guarded(a, identity, "terms");
    a->cfg.spawns = 4;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

void test_ids_reload(host_t *h)
{
    bridge_range_t ranges[1] = { { "terms:terms", 3, 8 } };
    bridge_artifact_t a;
    uint64_t ids[2] = {};

    if (!strcmp(h->arg, "common"))
        ranges[0].module = "game:other";
    h->cfg.ranges = ranges;
    h->cfg.range_count = 1;
    h->cfg.budget.references = 64;
    h->cfg.budget.sparse_sets = 2;
    if (host_open(h))
        return;
    state_terms(&a, "terms:terms@0.1.0");
    host_load(h, &a);
    state_terms(&a, "terms:terms@0.2.0");
    host_reload(h, &a);
    say_ids("reloaded", bridge_spawn(h->w, "terms:terms@0.2.0", ids, 2),
        ids, 2);
    host_close(h);
}

void test_ids_generation(host_t *h)
{
    bridge_range_t ranges[1] = { { nullptr, 62, 4 } };
    uint64_t at = (strcmp(h->arg, "seven") ? 5ull : 7ull) << 32 | 63;
    bridge_edit_t e = { BRIDGE_EDIT_DESTROY, 0, 5ull << 32 | 63, nullptr };
    bridge_artifact_t a;
    uint64_t ids[4] = {};

    h->cfg.ranges = ranges;
    h->cfg.range_count = 1;
    h->cfg.budget.references = 64;
    h->cfg.budget.sparse_sets = 2;
    if (host_open(h))
        return;
    state_terms(&a, "terms:terms@0.1.0");
    host_load(h, &a);
    printf("at %d\n", bridge_spawn_at(h->w, &at, 1));
    printf("destroyed %d\n", bridge_write(h->w, "terms:terms@0.1.0", &e, 1));
    say_ids("again", bridge_spawn_in(h->w, 0, ids, 4), ids, 4);
    host_close(h);
}
