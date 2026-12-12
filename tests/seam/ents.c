/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cases.h"

static void say_refs(host_t *h)
{
    static char room[512];
    const bridge_description_t *d = (const bridge_description_t *)room;
    const bridge_field_t *f;

    if (bridge_describe(h->w, "ents:refs_t", 0,
        (bridge_buffer_t){ room, sizeof(room) }) <= 0)
        return;
    f = (const bridge_field_t *)(room + d->fields);
    printf("refs_t kinds");
    for (uint32_t i = 0; i < d->field_count; i++)
        printf(" %u", (uint32_t)f[i].kind);
    printf("\n");
}

void test_ents(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.budget.references = 64;
    h->cfg.track_changes = BRIDGE_TRUE;
    if (host_open(h))
        return;
    test_state_guarded(&a, "ents:ents@0.1.0", h->arg);
    a.cfg.spawns = 16;
    host_load(h, &a);
    host_run_frames(h, 4);
    say_refs(h);
    host_close(h);
}

void test_terms(host_t *h)
{
    bridge_artifact_t a;

    h->cfg.budget.references = 64;
    h->cfg.budget.sparse_sets = 2;
    if (host_open(h))
        return;
    test_state_guarded(&a, "terms:terms@0.1.0", h->arg);
    a.cfg.spawns = 8;
    host_load(h, &a);
    test_say_systems(h);
    host_run_frames(h, 2);
    host_close(h);
}
