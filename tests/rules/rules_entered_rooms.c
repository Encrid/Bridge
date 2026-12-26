/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_entered.h"
#include "rules_texts.h"

/*
** The rule of a room that is null or short. A list gives its whole count, and
** fills the first items that fit. What a call needs and does not get refuses
** the call, with 1 text by the list of docs/extern/bridge.h.md, or with none.
*/

constexpr uint32_t ROOMS_LEN = 4096;
constexpr uint32_t ROOMS_ENTITIES = 9;
constexpr char ROOMS_TWO[] = "pb:two@0.1.0";

typedef struct {
    const char *name;
    size_t size;
    int (*list)(bridge_world_t *w, void *out, int max);
} rooms_list_t;

static int list_table_types(bridge_world_t *w, void *out, int max)
{
    bridge_table_row_t rows[2] = {};

    (void)bridge_list_tables(w, rows, 2);
    return (bridge_table_types(w, rows[1].table, out, max));
}

static int list_cells(bridge_world_t *w, void *out, int max)
{
    return (bridge_read_cells(w, 1, out, max));
}

static int list_changes(bridge_world_t *w, void *out, int max)
{
    return (bridge_read_changes(w, 0, out, max));
}

static int list_terms(bridge_world_t *w, void *out, int max)
{
    return (bridge_system_terms(w, 1, out, max));
}

static int list_after(bridge_world_t *w, void *out, int max)
{
    return (bridge_system_after(w, 2, out, max));
}

static int list_match(bridge_world_t *w, void *out, int max)
{
    const bridge_system_term_t term = { .type = 0, .access = BRIDGE_READ,
        .oper = BRIDGE_AND };

    return (bridge_match(w, &(bridge_match_t){ &term, 1, 0 }, out, max));
}

static int list_messages(bridge_world_t *w, void *out, int max)
{
    return (bridge_read_messages(w, 2, out, 4 * (uint32_t)max));
}

static int list_modules(bridge_world_t *w, void *out, int max)
{
    return (bridge_list_modules(w, out, max));
}

static int list_profile(bridge_world_t *w, void *out, int max)
{
    return (bridge_profile(w, out, max));
}

static int list_usage(bridge_world_t *w, void *out, int max)
{
    return (bridge_module_usage(w, out, max));
}

static int list_tables(bridge_world_t *w, void *out, int max)
{
    return (bridge_list_tables(w, out, max));
}

static int list_systems(bridge_world_t *w, void *out, int max)
{
    return (bridge_list_systems(w, out, max));
}

static const rooms_list_t LISTS_OF[] = {
    { "bridge_list_modules", sizeof(bridge_module_info_t), list_modules },
    { "bridge_profile", sizeof(bridge_profile_row_t), list_profile },
    { "bridge_module_usage", sizeof(bridge_module_usage_row_t),
        list_usage },
    { "bridge_list_tables", sizeof(bridge_table_row_t), list_tables },
    { "bridge_table_types", sizeof(uint32_t), list_table_types },
    { "bridge_read_cells", sizeof(bridge_cell_t), list_cells },
    { "bridge_read_changes", sizeof(bridge_changed_t), list_changes },
    { "bridge_list_systems", sizeof(bridge_system_row_t), list_systems },
    { "bridge_system_terms", sizeof(bridge_system_term_t), list_terms },
    { "bridge_system_after", sizeof(uint32_t), list_after },
    { "bridge_match", sizeof(uint64_t), list_match },
    { "bridge_read_messages", sizeof(uint32_t), list_messages }
};

static void state_bare(bridge_module_config_t *cfg, [[maybe_unused]] void *ud)
{
    cfg->spawns = BRIDGE_NONE;
    cfg->scratch = 4096;
}

static void state_share(bridge_module_config_t *cfg, [[maybe_unused]] void *ud)
{
    cfg->persistent = 64;
}

/* Some entities have 1 type, some 2, and some 3, and 2 messages wait. */
static bool fill(bridge_world_t *w)
{
    static const uint32_t value[4] = { 5 };
    uint64_t ids[ROOMS_ENTITIES];
    bridge_edit_t e[3 * ROOMS_ENTITIES];
    uint32_t n = 0;

    if (bridge_spawn(w, ENTERED_ME, ids, ROOMS_ENTITIES))
        return (false);
    for (uint32_t i = 0; i < ROOMS_ENTITIES; i++)
        for (uint32_t k = 0; k <= i % 3; k++)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, k == 2 ? 3 : k,
                ids[i], value };
    for (uint32_t i = 0; i < 2; i++)
        e[n++] = (bridge_edit_t){ BRIDGE_EDIT_SEND, 2, 0, value };
    return (!bridge_write(w, ENTERED_ME, e, n));
}

static bool open_world(plan_world_t *w, rules_try_t *t)
{
    const plan_module_t one = { .identity = ENTERED_ME, .file = "planned",
        .state = state_share };
    static const char *const TOGGLE[1] = { "pa:X" };
    const plan_module_t two = { .identity = ROOMS_TWO, .file = "planned",
        .reads = TOGGLE, .read_count = 1, .state = state_bare };
    plan_t p[2] = {};

    plan_add(&p[0], "t 1 %u 4 4 pa:T { uint32_t v; }", BRIDGE_TABLE);
    plan_add(&p[0], "t 1 %u 4 4 pa:U { uint32_t v; }", BRIDGE_SPARSE_SET);
    plan_add(&p[0], "t 1 %u 4 4 pa:V { uint32_t v; }", BRIDGE_MESSAGE);
    plan_add(&p[0], "t 1 %u 4 4 pa:W { uint32_t v; }", BRIDGE_TABLE);
    plan_add(&p[0], "t 1 %u 4 4 pa:X { uint32_t v; }", BRIDGE_TOGGLE);
    plan_add(&p[0], "s update 0.1.1 - -");
    plan_add(&p[0], "s update 0.1.1,3.1.1 0 -");
    plan_add(&p[0], "s update 0.1.1 0,1 -");
    plan_add(&p[1], "t 1 %u 8192 4 pb:B { uint32_t v[2048]; }",
        BRIDGE_MESSAGE);
    plan_add(&p[1], "f pa:X 4");
    plan_add(&p[1], "s present - - -");
    return ((!plan_open(w) && !plan_load(w, &p[0], &one)
        && !plan_load(w, &p[1], &two) && !bridge_run_phase(w->h.w, "update")
        && fill(w->h.w)) || kept_fail(t, "no world: %s", plan_heard.error));
}

/* A list in no room, in the whole room, and in each shorter one. */
static bool try_list(bridge_world_t *w, const rooms_list_t *l, rules_try_t *t)
{
    alignas(8) uint8_t whole[ROOMS_LEN];
    alignas(8) uint8_t room[ROOMS_LEN];
    const int count = l->list(w, nullptr, 0);
    const int most = (int)(ROOMS_LEN / l->size);
    uint32_t bytes;
    int got;

    memset(whole, ENTERED_FILL, ROOMS_LEN);
    got = l->list(w, whole, most);
    if (count < 2 || got != count || count > most)
        return (kept_fail(t, "%s gives %d with no room, and %d with one",
            l->name, count, got));
    for (int max = 0; max < count; max++) {
        memset(room, ENTERED_FILL, ROOMS_LEN);
        got = l->list(w, room, max);
        bytes = (uint32_t)max * (uint32_t)l->size;
        if (got != count || memcmp(room, whole, bytes))
            return (kept_fail(t, "%s in a room of %d gives %d, or other "
                "items, and it has %d", l->name, max, got, count));
        while (bytes < ROOMS_LEN && room[bytes] == ENTERED_FILL)
            bytes++;
        if (bytes < ROOMS_LEN)
            return (kept_fail(t, "%s in a room of %d writes byte %u", l->name,
                max, bytes));
    }
    return (true);
}

bool entered_try_rooms(rules_try_t *t)
{
    static plan_world_t w;
    bool ok;

    w = (plan_world_t){ .wide = true };
    ok = open_world(&w, t);
    for (uint32_t i = 0; ok && i < sizeof(LISTS_OF) / sizeof(*LISTS_OF); i++)
        ok = try_list(w.h.w, &LISTS_OF[i], t);
    ok = ok && entered_try_nulls(w.h.w, t);
    plan_close(&w);
    return (ok);
}
