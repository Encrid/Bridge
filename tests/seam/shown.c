/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static void load_shown(host_t *h)
{
    bridge_artifact_t a;

    host_state_guarded(&a, "shown:shown@0.1.0", "shown");
    a.cfg.spawns = 8;
    a.cfg.persistent = 256;
    host_load(h, &a);
}

static void say_types(host_t *h)
{
    alignas(8) uint8_t room[512];
    const bridge_description_t *d = (const void *)room;
    int count = bridge_count_types(h->w);
    int64_t size;

    printf("types %d\n", count);
    for (int i = 0; i < count; i++) {
        size = bridge_describe(h->w, nullptr, (uint32_t)i,
            (bridge_buffer_t){ room, sizeof(room) });
        if (size > 0 && size <= (int64_t)sizeof(room))
            printf("type %d %.*s fields %u\n", i,
                (int)d->declaration.name_len,
                (const char *)room + d->declaration.name, d->field_count);
    }
}

static void say_sizes(host_t *h)
{
    alignas(8) uint8_t room[16];
    int64_t size;

    memset(room, 0xAB, sizeof(room));
    size = bridge_describe(h->w, "shown:Pos", 0, (bridge_buffer_t){ room,
        0 });
    printf("size of Pos %lld, room untouched %s\n", (long long)size,
        room[0] == 0xAB ? "yes" : "no");
    printf("no such name %lld, no such index %lld\n",
        (long long)bridge_describe(h->w, "shown:Nope", 0,
            (bridge_buffer_t){ room, sizeof(room) }),
        (long long)bridge_describe(h->w, nullptr, 99,
            (bridge_buffer_t){ room, sizeof(room) }));
}

void test_set_shown(host_t *h)
{
    h->cfg.backend_count = 1;
    h->sink = host_print_record;
}

void test_shown(host_t *h)
{
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (host_open(h))
        return;
    load_shown(h);
    if (!strcmp(h->arg, "types"))
        say_types(h);
    if (!strcmp(h->arg, "sizes"))
        say_sizes(h);
    if (!strcmp(h->arg, "tables"))
        test_say_tables(h);
    if (!strcmp(h->arg, "cells"))
        test_say_cells(h);
    if (!strcmp(h->arg, "text"))
        test_say_text(h);
    if (!strcmp(h->arg, "bounds"))
        test_say_bounds(h);
    if (!strcmp(h->arg, "emptied"))
        test_say_emptied(h);
    host_close(h);
}
