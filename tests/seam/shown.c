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

    host_state_guarded(&a, "shown:shown@0.1.0",
        strncmp(h->arg, "skip-heard", 10) ? "shown" : "shown-heard");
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

static const struct {
    const char *arg;
    void (*say)(host_t *h);
} SAYS[] = {
    { "types", say_types }, { "sizes", say_sizes },
    { "tables", test_say_tables }, { "cells", test_say_cells },
    { "text", test_say_text }, { "bounds", test_say_bounds },
    { "emptied", test_say_emptied }, { "write", test_say_write },
    { "refused", test_say_refused }, { "systems", test_say_systems },
    { "systems-two", test_say_systems_two }, { "relay", test_say_relay },
    { "systems-kinds", test_say_systems_kinds },
    { "found", test_say_found }, { "found-late", test_say_found_late },
    { "found-bad", test_say_found }, { "relay-bad", test_say_relay_bad },
    { "found-twice", test_say_found_twice }, { "toggle-off", test_say_toggle },
    { "toggle-on", test_say_toggle }, { "toggle-refused", test_say_toggle },
    { "toggle-none", test_say_toggle_none }, { "spawn-more", test_say_spawn_more },
    { "relay-smaller", test_say_relay_sized },
    { "relay-larger", test_say_relay_sized },
    { "relay-text", test_say_relay_text },
    { "relay-text-inside", test_say_relay_text },
    { "found-reload", test_say_found_reload },
    { "found-pending", test_say_found_pending },
    { "found-none", test_say_found_pending },
    { "skip-dead", test_say_skip }, { "skip-alive", test_say_skip },
    { "skip-after", test_say_skip_list }, { "skip-apart", test_say_skip_list },
    { "skip-refused", test_say_skip_list },
    { "skip-toggled", test_say_skip_list },
    { "skip-only", test_say_skip_list }, { "skip-absent", test_say_skip_list },
    { "skip-once", test_say_skip_list }, { "skip-twice", test_say_skip_list },
    { "skip-heard", test_say_skip_heard },
    { "skip-heard-dead", test_say_skip_heard },
    { "skip-heard-left", test_say_skip_heard },
    { "skip-heard-left-dead", test_say_skip_heard },
    { "value-all", test_say_value }, { "value-bare", test_say_value },
    { "value-dead", test_say_value }, { "value-off", test_say_value },
    { "value-on", test_say_value }, { "value-short", test_say_value },
    { "kept", test_say_kept },
    { "value-id0-pos", test_say_value_call },
    { "value-id-pos", test_say_value_call },
    { "value-id0-world", test_say_value_call },
    { "value-id-world", test_say_value_call },
    { "value-past", test_say_value_call },
    { "value-dead-short", test_say_value_call },
    { "value-dead-long", test_say_value_call },
};

void test_shown(host_t *h)
{
    h->cfg.budget.sparse_sets = 1;
    h->cfg.budget.direct_indexed = 1;
    if (!strncmp(h->arg, "skip-heard", 10))
        h->cfg.observer_passes = strstr(h->arg, "left") ? 1 : 2;
    if (host_open(h))
        return;
    load_shown(h);
    for (size_t i = 0; i < sizeof(SAYS) / sizeof(*SAYS); i++)
        if (!strcmp(h->arg, SAYS[i].arg))
            SAYS[i].say(h);
    host_close(h);
}
