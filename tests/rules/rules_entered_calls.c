/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include <string.h>

#include "rules_entered.h"

/* The part gives each call of its own, so its last one is the plain call. */
#undef bridge_destroy

/* The places of the types in the list of the world, in order of the names. */
constexpr uint32_t ENTERED_SPARSE = 1;
constexpr uint32_t ENTERED_MESSAGE = 2;
constexpr uint32_t ENTERED_LISTS = 3;

static const uint8_t ZERO[64];

static int64_t load(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    bridge_artifact_t a;

    host_state_plain(&a, "test:ok@0.1.0", nullptr);
    host_name_module(&a, "ok");
    return (bridge_load(w, &a));
}

static int64_t reload(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    uint32_t at)
{
    bridge_artifact_t a[2];

    host_state_plain(&a[0], ENTERED_ME, nullptr);
    host_name_module(&a[0], "planned");
    a[1] = a[0];
    return (bridge_reload(w, a, 1 + (at & 1)));
}

static int64_t unload(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_unload(w, ENTERED_ME));
}

static int64_t destroy(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_destroy(w));
}

static int64_t run_phase(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_run_phase(w, "update"));
}

static int64_t set_order(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_set_order(w, nullptr, 0));
}

static int64_t set_trace(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_set_trace(w, nullptr, nullptr));
}

static int64_t set_system(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_set_system(w, 0, false));
}

static int64_t spawn(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_spawn(w, ENTERED_ME, (uint64_t *)room, 1));
}

static int64_t spawn_at(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    const uint64_t id = (1ull << 32) + 300;

    return (bridge_spawn_at(w, &id, 1));
}

static int64_t spawn_in(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_spawn_in(w, 0, (uint64_t *)room, 1));
}

static int64_t write_none(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    const bridge_edit_t e = { BRIDGE_EDIT_DESTROY, 0, 1ull << 32, nullptr };

    return (bridge_write(w, ENTERED_ME, &e, 1));
}

static int64_t alloc(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_alloc(w, ENTERED_ME, ZERO, 8));
}

static int64_t relay(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    const bridge_relay_t r = { .out = { room, ENTERED_ROOM } };

    return (bridge_relay(w, &r));
}

static int64_t apply(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_apply_image(w, ZERO, sizeof(ZERO)));
}

static int64_t seed(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_seed_image(w, ZERO, sizeof(ZERO)));
}

static int64_t list_modules(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_list_modules(w, (void *)room, 4));
}

static int64_t profile(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_profile(w, (void *)room, 4));
}

static int64_t usage(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_usage(w, (void *)room, nullptr));
}

static int64_t module_usage(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_module_usage(w, (void *)room, 1));
}

static int64_t describe(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_describe(w, nullptr, at, (bridge_buffer_t){ room,
        ENTERED_ROOM }));
}

static int64_t count_types(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_count_types(w));
}

static int64_t list_tables(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_list_tables(w, (void *)room, 4));
}

/* Inside a call the list is refused too, so the place is a table then. */
static int64_t table_types(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    bridge_table_row_t first = { .table = 1 };

    (void)bridge_list_tables(w, &first, 1);
    return (bridge_table_types(w, at ? at : first.table, (void *)room, 4));
}

static int64_t read_column(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    bridge_table_row_t first = { .table = 1 };

    (void)bridge_list_tables(w, &first, 1);
    return (bridge_read_column(w, at ? at : first.table, 0, (void *)room));
}

static int64_t read_cells(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_read_cells(w, at ? at : ENTERED_SPARSE, (void *)room, 4));
}

static int64_t read_value(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_read_value(w, 1ull << 32 | 1, at, (bridge_buffer_t){
        room, ENTERED_ROOM }));
}

static int64_t read_messages(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_read_messages(w, at ? at : ENTERED_MESSAGE, room, 8));
}

static int64_t read_list(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    const bridge_list_ref_t ref = { .type = at ? at : ENTERED_LISTS,
        .id = 1ull << 32 | 1 };
    const void *items = ZERO;
    uint32_t count = UINT32_MAX;
    const int64_t got = bridge_read_list(w, ref, &items, &count);

    if (got >= 0 || items != ZERO || count != UINT32_MAX)
        memcpy(room, &count, sizeof(count));
    return (got);
}

static int64_t read_tick(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_read_tick(w));
}

static int64_t read_changes(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_read_changes(w, at, (void *)room, 8));
}

static int64_t take_image(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_take_image(w, (bridge_buffer_t){ room, ENTERED_ROOM }));
}

static int64_t take_delta(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_take_delta(w, 0, (bridge_buffer_t){ room,
        ENTERED_ROOM }));
}

static int64_t checksum(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_checksum(w, (void *)room));
}

static int64_t list_systems(bridge_world_t *w, uint8_t *room,
    [[maybe_unused]] uint32_t at)
{
    return (bridge_list_systems(w, (void *)room, 4));
}

static int64_t system_terms(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_system_terms(w, at, (void *)room, 4));
}

static int64_t system_after(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    return (bridge_system_after(w, at, (void *)room, 4));
}

static int64_t system_on(bridge_world_t *w, [[maybe_unused]] uint8_t *room,
    uint32_t at)
{
    return (bridge_system_on(w, at));
}

static int64_t match(bridge_world_t *w, uint8_t *room, uint32_t at)
{
    const bridge_system_term_t term = { .type = at, .access = BRIDGE_READ,
        .oper = BRIDGE_AND };
    const bridge_match_t query = { &term, 1, 0 };

    return (bridge_match(w, &query, (void *)room, 4));
}

static const entered_fn_t FUNCTIONS[] = {
    { "bridge_load", GIVES_1, load, BOTH },
    { "bridge_reload", GIVES_1, reload, BOTH },
    { "bridge_unload", GIVES_1, unload, BOTH },
    { "bridge_destroy", GIVES_1, destroy, HELD },
    { "bridge_run_phase", GIVES_1, run_phase, BOTH },
    { "bridge_set_order", GIVES_1, set_order, BOTH },
    { "bridge_set_trace", GIVES_1, set_trace, FREE },
    { "bridge_set_system", GIVES_1, set_system, HELD },
    { "bridge_spawn", GIVES_1, spawn, BOTH },
    { "bridge_spawn_at", GIVES_1, spawn_at, BOTH },
    { "bridge_spawn_in", GIVES_1, spawn_in, BOTH },
    { "bridge_write", GIVES_1, write_none, BOTH },
    { "bridge_alloc", GIVES_LESS, alloc, BOTH },
    { "bridge_apply_image", GIVES_LESS, apply, BOTH },
    { "bridge_seed_image", GIVES_LESS, seed, BOTH },
    { "bridge_relay", GIVES_LESS, relay, FREE },
    { "bridge_describe", GIVES_LESS, describe, FREE },
    { "bridge_count_types", GIVES_LESS, count_types, FREE },
    { "bridge_list_tables", GIVES_LESS, list_tables, FREE },
    { "bridge_table_types", GIVES_LESS, table_types, FREE },
    { "bridge_read_column", GIVES_LESS, read_column, FREE },
    { "bridge_read_cells", GIVES_LESS, read_cells, FREE },
    { "bridge_read_value", GIVES_LESS, read_value, FREE },
    { "bridge_read_messages", GIVES_LESS, read_messages, FREE },
    { "bridge_read_list", GIVES_LESS, read_list, FREE },
    { "bridge_read_tick", GIVES_LESS, read_tick, FREE },
    { "bridge_read_changes", GIVES_LESS, read_changes, FREE },
    { "bridge_take_image", GIVES_LESS, take_image, BOTH },
    { "bridge_take_delta", GIVES_LESS, take_delta, BOTH },
    { "bridge_checksum", GIVES_LESS, checksum, BOTH },
    { "bridge_list_systems", GIVES_LESS, list_systems, FREE },
    { "bridge_system_terms", GIVES_LESS, system_terms, FREE },
    { "bridge_system_after", GIVES_LESS, system_after, FREE },
    { "bridge_system_on", GIVES_LESS, system_on, FREE },
    { "bridge_match", GIVES_LESS, match, FREE },
    { "bridge_list_modules", LISTS, list_modules, FREE },
    { "bridge_profile", LISTS, profile, FREE },
    { "bridge_usage", LISTS, usage, FREE },
    { "bridge_module_usage", LISTS, module_usage, FREE }
};

uint32_t entered_list(const entered_fn_t **functions)
{
    *functions = FUNCTIONS;
    return (sizeof(FUNCTIONS) / sizeof(*FUNCTIONS));
}

bool entered_has_place(const entered_fn_t *f, int64_t *want)
{
    static int64_t (*const PLACED[])(bridge_world_t *, uint8_t *, uint32_t)
        = { describe, read_column, table_types, read_cells, read_value,
        read_messages, read_list, system_terms, system_after, system_on,
        match };
    uint32_t i = 0;

    while (i < sizeof(PLACED) / sizeof(*PLACED) && PLACED[i] != f->call)
        i++;
    *want = i < 2 ? 0 : -1;
    return (i < sizeof(PLACED) / sizeof(*PLACED));
}
