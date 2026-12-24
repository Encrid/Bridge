/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "cases.h"

static const bridge_setting_t TEST_WIDE[6] = {
    { .key = "e16", .kind = BRIDGE_INT, .v = { .i = 1 } },
    { .key = "e32", .kind = BRIDGE_INT, .v = { .i = 1 } },
    { .key = "eu8", .kind = BRIDGE_INT, .v = { .i = 1 } },
    { .key = "names", .kind = BRIDGE_STRING, .v = { .s = "a" } },
    { .key = "pair", .kind = BRIDGE_INT, .v = { .i = 1 } },
    { .key = "mask64", .kind = BRIDGE_INT, .v = { .i = 1 } }
};

static const bridge_value_t TEST_NAMES[3] = { { .s = "ab" }, { .s = "cde" },
    { .s = "f" } };
static const bridge_value_t TEST_LEVELS[3] = { { .i = 1 }, { .i = -2 },
    { .i = 3 } };
static const bridge_value_t TEST_HIGH[3] = { { .i = 1 }, { .i = 40'000 },
    { .i = 3 } };
static const bridge_value_t TEST_LONG[2] = {
    { .s = "a text of forty bytes, which is long ok" },
    { .s = "another text of forty bytes, also long!" } };

static const bridge_setting_list_t TEST_NAMES_2 = { .item = BRIDGE_STRING,
    .count = 2, .items = TEST_NAMES };
static const bridge_setting_list_t TEST_NAMES_3 = { .item = BRIDGE_STRING,
    .count = 3, .items = TEST_NAMES };
static const bridge_setting_list_t TEST_LEVELS_2 = { .item = BRIDGE_INT,
    .count = 2, .items = TEST_LEVELS };
static const bridge_setting_list_t TEST_LEVELS_3 = { .item = BRIDGE_INT,
    .count = 3, .items = TEST_LEVELS };
static const bridge_setting_list_t TEST_HIGH_3 = { .item = BRIDGE_INT,
    .count = 3, .items = TEST_HIGH };
static const bridge_setting_list_t TEST_LONG_2 = { .item = BRIDGE_STRING,
    .count = 2, .items = TEST_LONG };

static const struct {
    const char *arg;
    bridge_setting_t s;
} TEST_LISTS[] = {
    { "list-names", { .key = "names", .kind = BRIDGE_LIST,
        .v = { .l = &TEST_NAMES_2 } } },
    { "list-count", { .key = "names", .kind = BRIDGE_LIST,
        .v = { .l = &TEST_NAMES_3 } } },
    { "list-ints-names", { .key = "names", .kind = BRIDGE_LIST,
        .v = { .l = &TEST_LEVELS_2 } } },
    { "list-levels", { .key = "levels", .kind = BRIDGE_LIST,
        .v = { .l = &TEST_LEVELS_3 } } },
    { "list-high", { .key = "levels", .kind = BRIDGE_LIST,
        .v = { .l = &TEST_HIGH_3 } } },
    { "list-pair", { .key = "pair", .kind = BRIDGE_LIST,
        .v = { .l = &TEST_LEVELS_2 } } },
    { "list-title", { .key = "title", .kind = BRIDGE_LIST,
        .v = { .l = &TEST_NAMES_2 } } },
    { "list-path", { .key = "path", .kind = BRIDGE_LIST,
        .v = { .l = &TEST_NAMES_2 } } },
    { "list-long", { .key = "names", .kind = BRIDGE_LIST,
        .v = { .l = &TEST_LONG_2 } } },
    { "levels-int", { .key = "levels", .kind = BRIDGE_INT, .v = { .i = 1 } } }
};

static bool pick_list(const host_t *h, bridge_setting_t *wide)
{
    constexpr size_t count = sizeof(TEST_LISTS) / sizeof(*TEST_LISTS);

    for (size_t i = 0; i < count; i++) {
        if (!strcmp(h->arg, TEST_LISTS[i].arg)) {
            wide[3] = TEST_LISTS[i].s;
            return (true);
        }
    }
    return (false);
}

static uint32_t pick_settings(const host_t *h, bridge_setting_t *wide)
{
    if (pick_list(h, wide))
        return (4);
    if (!strcmp(h->arg, "low"))
        wide[2].v.i = -1;
    if (!strcmp(h->arg, "high"))
        wide[2].v.i = 256;
    if (!strcmp(h->arg, "masktop"))
        wide[5].v.i = INT64_MIN;
    if (!strcmp(h->arg, "names"))
        return (4);
    if (!strcmp(h->arg, "pair")) {
        wide[3] = wide[4];
        return (4);
    }
    if (!strncmp(h->arg, "mask", 4)) {
        wide[3] = wide[5];
        return (4);
    }
    return (3);
}

void test_state_wide(host_t *h)
{
    bridge_artifact_t a;
    bridge_setting_t wide[6];
    uint32_t count = 0;
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    memcpy(wide, TEST_WIDE, sizeof(wide));
    count = pick_settings(h, wide);
    if (!strcmp(h->arg, "list-long"))
        h->cfg.budget.heap = 64;
    if (host_open(h))
        return;
    test_state_guarded_minting(&a, "game:settings@0.1.0", "settings-wide");
    a.cfg.config = "game:Settings";
    a.cfg.settings = wide;
    a.cfg.setting_count = count;
    a.cfg.persistent = 64;
    host_load(h, &a);
    (void)bridge_usage(h->w, &used, &most);
    printf("heap used %lld\n", (long long)used.heap);
    host_run_frames(h, 1);
    host_close(h);
}
