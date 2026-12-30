/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUTS_OWN
#include "rules_inputs.h"
#include "rules_plan.h"

constexpr int LAWS_MODULES = INPUTS_MODULES;
constexpr uint32_t LAWS_COUNT = 9;

static char broken[160];

/* A key of the budget, as bridge_usage tells it and as the lists give it. */
typedef struct {
    const char *name;
    uint64_t told;
    uint64_t listed;
} law_t;

static uint64_t count_terms(bridge_world_t *w, int systems)
{
    uint64_t most = 0;
    int count;

    for (int i = 0; i < systems; i++) {
        count = bridge_system_terms(w, (uint32_t)i, nullptr, 0);
        most = count > 0 && (uint64_t)count > most ? (uint64_t)count : most;
    }
    return (most);
}

/*
** What bridge_usage tells of a world is what its lists hold, after each phase
** of each part: docs/extern/bridge.h.md, *bridge_usage*.
*/
void inputs_judge(bridge_world_t *w)
{
    static bridge_module_usage_row_t rows[LAWS_MODULES];
    bridge_budget_t used = {};
    bridge_budget_t most = {};
    const int modules = bridge_module_usage(w, rows, LAWS_MODULES);
    const int systems = bridge_list_systems(w, nullptr, 0);
    uint64_t bytes = 0;
    uint64_t owned = 0;

    if (modules > LAWS_MODULES)
        inputs_break("has more modules than its law reads",
            (uint64_t)modules, (uint64_t)LAWS_MODULES);
    if (broken[0] || modules < 0 || modules > LAWS_MODULES || systems < 0
        || bridge_usage(w, &used, &most))
        return;
    for (int i = 0; i < modules; i++) {
        bytes += rows[i].persistent;
        owned += (uint64_t)rows[i].systems + rows[i].observers;
    }
    const law_t laws[LAWS_COUNT] = {
        { "modules", used.modules, (uint64_t)modules },
        { "modules", used.modules, (uint64_t)bridge_list_modules(w, nullptr,
            0) },
        { "systems", used.systems, (uint64_t)systems },
        { "systems", used.systems, owned },
        { "types", used.types, (uint64_t)bridge_count_types(w) },
        { "persistent", used.persistent, bytes },
        { "terms", used.terms, count_terms(w, systems) },
        { "most modules", most.modules, used.modules },
        { "most types", most.types, used.types }
    };

    for (uint32_t i = 0; i < LAWS_COUNT; i++)
        if (laws[i].told != laws[i].listed)
            (void)snprintf(broken, sizeof(broken), "the usage of a world "
                "tells %llu %s, and its lists hold %llu",
                (unsigned long long)laws[i].told, laws[i].name,
                (unsigned long long)laws[i].listed);
}

/* What a phase broke since the last call, or an empty text. */
const char *inputs_take_broken(void)
{
    static char last[sizeof(broken)];

    (void)snprintf(last, sizeof(last), "%s", broken);
    broken[0] = '\0';
    return (last);
}

void inputs_break(const char *law, uint64_t is, uint64_t due)
{
    if (!broken[0])
        (void)snprintf(broken, sizeof(broken), "a world %s: %llu, and not "
            "%llu", law, (unsigned long long)is,
            (unsigned long long)due);
}

/* The image of a world that can give one, or null. */
uint8_t *inputs_take(bridge_world_t *w, int64_t *len)
{
    uint8_t *at;

    *len = bridge_take_image(w, (bridge_buffer_t){});
    at = *len > 0 ? malloc((size_t)*len) : nullptr;
    if (at)
        *len = bridge_take_image(w, (bridge_buffer_t){ at, (uint64_t)*len });
    return (at);
}

/* A world takes its own image, and then gives the same bytes. */
void inputs_judge_image(bridge_world_t *w)
{
    int64_t len[2];
    uint8_t *was = inputs_take_due(w, &len[0]);
    uint8_t *is = nullptr;

    if (was && bridge_apply_image(w, was, (uint64_t)len[0]))
        inputs_break("refuses its own image", 1, 0);
    else if (was)
        is = inputs_take_due(w, &len[1]);
    if (is && (len[0] != len[1] || memcmp(is, was, (size_t)len[0])))
        inputs_break("gives another image after it took its own",
            (uint64_t)len[1], (uint64_t)len[0]);
    free(was);
    free(is);
}

/*
** With its last module, a world loses each use of its budget but the entities
** and the messages, which stay for the host to the first barrier of its next
** call: docs/extern/bridge.h.md, *The messages*.
** A world that stopped has no checksum, and it unloads no module.
** A new world that took an image calls it too: rules_inputs_peer.c.
*/
void inputs_judge_empty(bridge_world_t *w)
{
    static bridge_module_info_t list[LAWS_MODULES];
    bridge_budget_t b = {};
    uint64_t sum;
    const int n = bridge_list_modules(w, list, LAWS_MODULES);

    if (n > LAWS_MODULES)
        inputs_break("has more modules than its law reads", (uint64_t)n,
            (uint64_t)LAWS_MODULES);
    if (n < 0 || n > LAWS_MODULES || bridge_checksum(w, &sum))
        return;
    for (int i = n; i-- > 0;) {
        (void)bridge_list_modules(w, list, LAWS_MODULES);
        if (!bridge_unload(w, list[i].identity))
            continue;
        if (!bridge_checksum(w, &sum))
            inputs_break("keeps a module", (uint64_t)i + 1, 0);
        return;
    }
    if (bridge_usage(w, &b, nullptr))
        return;
    const law_t laws[11] = { { "modules", b.modules, 0 },
        { "types", b.types, 0 }, { "systems", b.systems, 0 },
        { "terms", b.terms, 0 }, { "persistent", b.persistent, 0 },
        { "columns", b.columns, 0 }, { "tables", b.tables, 0 },
        { "sparse sets", (uint64_t)b.sparse_sets, 0 },
        { "direct-indexed", (uint64_t)b.direct_indexed, 0 },
        { "references", (uint64_t)b.references, 0 },
        { "bytes of heap", (uint64_t)b.heap, 0 } };

    for (uint32_t i = 0; i < 11; i++)
        if (laws[i].told)
            inputs_break(laws[i].name, laws[i].told, 0);
}

/*
** From a sink, a world refuses its end and each image, and it goes on. Its modules
** get their own memory back after the new world, for the shutdown.
*/
int inputs_destroy(bridge_world_t *w)
{
    if (inputs_hears())
        return (bridge_destroy(w));
    if (inputs_ends_calm(w) && inputs_reads(w)) {
        plan_turn_libraries(PLAN_BESIDE, false);
        inputs_meet_peer(w, INPUTS_NEW);
        plan_turn_libraries(PLAN_BESIDE, true);
    }
    if (w && inputs_moves()) {
        inputs_judge_image(w);
        inputs_rerun(w);
        inputs_judge_empty(w);
    }
    inputs_drop(w);
    inputs_drop_first(w);
    inputs_drop_story(w);
    inputs_drop_since(w);
    return (bridge_destroy(w));
}
