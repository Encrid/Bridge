/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_entered.h"
#include "rules_texts.h"

static const uint32_t VALUE[2] = { 1, 2 };

static int64_t null_destroy([[maybe_unused]] bridge_world_t *w)
{
    return (bridge_destroy(nullptr));
}

static int64_t null_trace([[maybe_unused]] bridge_world_t *w)
{
    return (bridge_set_trace(nullptr, nullptr, nullptr));
}

static int64_t null_switch([[maybe_unused]] bridge_world_t *w)
{
    return (bridge_set_system(nullptr, 0, true));
}

static int64_t null_on([[maybe_unused]] bridge_world_t *w)
{
    return (bridge_system_on(nullptr, 0));
}

static int64_t null_apply(bridge_world_t *w)
{
    return (bridge_apply_image(w, nullptr, 8));
}

static int64_t null_seed(bridge_world_t *w)
{
    return (bridge_seed_image(w, nullptr, 8));
}

static int64_t null_checksum(bridge_world_t *w)
{
    return (bridge_checksum(w, nullptr));
}

static int64_t null_column(bridge_world_t *w)
{
    bridge_table_row_t row = {};

    (void)bridge_list_tables(w, &row, 1);
    return (bridge_read_column(w, row.table, 0, nullptr));
}

static int64_t null_items(bridge_world_t *w)
{
    return (bridge_read_list(w, (bridge_list_ref_t){}, nullptr, nullptr));
}

static int64_t null_relay(bridge_world_t *w)
{
    return (bridge_relay(w, nullptr));
}

static int64_t null_query(bridge_world_t *w)
{
    return (bridge_match(w, nullptr, nullptr, 0));
}

static int64_t null_terms(bridge_world_t *w)
{
    return (bridge_match(w, &(bridge_match_t){ nullptr, 1, 0 }, nullptr, 0));
}

static int64_t no_terms(bridge_world_t *w)
{
    const bridge_system_term_t term = {};

    return (bridge_match(w, &(bridge_match_t){ &term, 0, 0 }, nullptr, 0));
}

static int64_t null_phase(bridge_world_t *w)
{
    return (bridge_run_phase(w, nullptr));
}

static int64_t empty_phase(bridge_world_t *w)
{
    return (bridge_run_phase(w, ""));
}

static int64_t short_phase(bridge_world_t *w)
{
    return (bridge_run_phase(w, "updat"));
}

static int64_t long_phase(bridge_world_t *w)
{
    return (bridge_run_phase(w, "updates"));
}

static int64_t other_phase(bridge_world_t *w)
{
    return (bridge_run_phase(w, "Update"));
}

static int64_t null_order(bridge_world_t *w)
{
    return (bridge_set_order(w, nullptr, 1));
}

static int64_t null_unload(bridge_world_t *w)
{
    return (bridge_unload(w, nullptr));
}

static int64_t null_writer(bridge_world_t *w)
{
    uint64_t id;

    return (bridge_spawn(w, nullptr, &id, 1));
}

static int64_t null_ids(bridge_world_t *w)
{
    return (bridge_spawn(w, ENTERED_ME, nullptr, 1));
}

static int64_t null_bytes(bridge_world_t *w)
{
    return (bridge_alloc(w, ENTERED_ME, nullptr, 1));
}

static int64_t bare_spawn(bridge_world_t *w)
{
    uint64_t id;

    return (bridge_spawn(w, "pb:two@0.1.0", &id, 1));
}

/* The last 2 types of the list: a toggle of another module, and a message. */
static int64_t edit_two(bridge_world_t *w, uint32_t kind, uint32_t type)
{
    static const uint8_t bytes[8192];
    const bridge_edit_t e = { kind, type, kind == BRIDGE_EDIT_TOGGLE,
        bytes };

    return (bridge_write(w, "pb:two@0.1.0", &e, 1));
}

static int64_t big_send(bridge_world_t *w)
{
    return (edit_two(w, BRIDGE_EDIT_SEND, 5));
}

static int64_t strange_toggle(bridge_world_t *w)
{
    return (edit_two(w, BRIDGE_EDIT_TOGGLE, 4));
}

static int64_t none_spawn(bridge_world_t *w)
{
    return (bridge_spawn(w, ENTERED_ME, nullptr, 0));
}

static int64_t null_usage(bridge_world_t *w)
{
    bridge_budget_t used = {};
    bridge_budget_t most[2] = {};

    return (bridge_usage(w, nullptr, nullptr) | bridge_usage(w, &used,
        &most[0]) | bridge_usage(w, nullptr, &most[1])
        | (memcmp(&most[0], &most[1], sizeof(used)) != 0));
}

/* An empty share takes no byte of the room of the next one. */
static int64_t empty_alloc(bridge_world_t *w)
{
    const int64_t at = bridge_alloc(w, ENTERED_ME, nullptr, 0);
    const int64_t next = bridge_alloc(w, ENTERED_ME, VALUE, sizeof(VALUE));

    return (at < 0 || next < 0 || (at && at != next));
}

static const struct {
    const char *name;
    int64_t (*call)(bridge_world_t *w);
    int64_t want;
    const char *says;
} NULLS[] = {
    { "a null world to destroy", null_destroy, 0, "" },
    { "a null world to trace", null_trace, 1, "" },
    { "a null world to switch", null_switch, 1, "" },
    { "a null world to ask", null_on, -1, "" },
    { "a null image", null_apply, -1, "" },
    { "a null seed", null_seed, -1, "" },
    { "a null checksum", null_checksum, -1, "" },
    { "a null column", null_column, -1, "" },
    { "null items", null_items, -1, "" },
    { "a null relay", null_relay, -1, "" },
    { "null budgets", null_usage, 0, "" },
    { "a null query", null_query, -1, "no query matches: it gives no term" },
    { "null terms", null_terms, -1, "no query matches: it gives no term" },
    { "no terms", no_terms, -1, "no query matches: it gives no term" },
    { "a null phase", null_phase, 1, "phase '' is not one the deployment "
        "declared" },
    { "an empty phase", empty_phase, 1, "phase '' is not one the "
        "deployment declared" },
    { "a phase that lacks a letter", short_phase, 1, "phase 'updat' is not one the "
        "deployment declared" },
    { "a phase with a letter too many", long_phase, 1, "phase 'updates' is not one the "
        "deployment declared" },
    { "a phase in other letters", other_phase, 1, "phase 'Update' is not one the "
        "deployment declared" },
    { "a null order", null_order, 1, "[order] has 1 pairs Bridge cannot "
        "read" },
    { "a null module to unload", null_unload, 1, "no module '' is loaded, "
        "so none is unloaded" },
    { "a null module that spawns", null_writer, 1, "no running module '' "
        "writes" },
    { "null ids", null_ids, 1, "module 'pa:one@0.1.0' spawns nothing: it "
        "gives no list" },
    { "null bytes", null_bytes, -1, "module 'pa:one@0.1.0' allocates "
        "nothing: it gives no bytes" },
    { "a module with no spawns", bare_spawn, 1, "module 'pb:two@0.1.0' "
        "spawns nothing: it holds 0 ids, and 1 are asked" },
    { "a message past the scratch arena", big_send, 1, "module "
        "'pb:two@0.1.0' writes nothing: the value of 'pb:B' does not fit in "
        "its scratch arena" },
    { "a toggle with no grant", strange_toggle, 1, "module 'pb:two@0.1.0' "
        "writes nothing: it may not toggle 'pa:X': no grant says so" },
    { "no spawn", none_spawn, 0, "" },
    { "an empty alloc", empty_alloc, 0, "" }
};

bool entered_try_nulls(bridge_world_t *w, rules_try_t *t)
{
    int64_t got;

    for (uint32_t i = 0; i < sizeof(NULLS) / sizeof(*NULLS); i++) {
        plan_forget();
        got = NULLS[i].call(w);
        if (got != NULLS[i].want || strcmp(plan_heard.error, NULLS[i].says)
            || plan_heard.count != (NULLS[i].says[0] != '\0'))
            return (kept_fail(t, "%s gives %lld, and says \"%s\", and not "
                "\"%s\"", NULLS[i].name, (long long)got, plan_heard.error,
                NULLS[i].says));
    }
    return (true);
}
