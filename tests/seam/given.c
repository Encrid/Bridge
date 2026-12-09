/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "cases.h"

static const bridge_value_t TEST_INTS[2] = { { .i = -3 }, { .i = 5 } };
static const bridge_value_t TEST_FLOATS[1] = { { .f = 2.5 } };
static const bridge_value_t TEST_BOOLS[2] = { { .b = true }, { .b = false } };

static const bridge_setting_t TEST_GIVEN[9] = {
    { .key = "on", .kind = BRIDGE_BOOL, .v = { .b = true } },
    { .key = "count", .kind = BRIDGE_INT, .v = { .i = -7 } },
    { .key = "ratio", .kind = BRIDGE_FLOAT, .v = { .f = 0.25 } },
    { .key = "name", .kind = BRIDGE_STRING, .v = { .s = "hello" } },
    { .key = "types", .kind = BRIDGE_LIST },
    { .key = "ints", .kind = BRIDGE_LIST },
    { .key = "floats", .kind = BRIDGE_LIST },
    { .key = "bools", .kind = BRIDGE_LIST },
    { .key = "empty", .kind = BRIDGE_LIST }
};

typedef struct {
    bridge_value_t names[3];
    bridge_setting_list_t lists[5];
    bridge_setting_t s[9];
} test_given_t;

static void fill(test_given_t *g)
{
    g->names[0].s = "kind:body_t";
    g->names[1].s = "kind:team_t";
    g->names[2].s = "x";
    g->lists[0] = (bridge_setting_list_t){ .item = BRIDGE_STRING,
        .count = 3, .items = g->names };
    g->lists[1] = (bridge_setting_list_t){ .item = BRIDGE_INT, .count = 2,
        .items = TEST_INTS };
    g->lists[2] = (bridge_setting_list_t){ .item = BRIDGE_FLOAT, .count = 1,
        .items = TEST_FLOATS };
    g->lists[3] = (bridge_setting_list_t){ .item = BRIDGE_BOOL, .count = 2,
        .items = TEST_BOOLS };
    g->lists[4] = (bridge_setting_list_t){};
    memcpy(g->s, TEST_GIVEN, sizeof(g->s));
    for (uint32_t i = 0; i < 5; i++)
        g->s[4 + i].v.l = &g->lists[i];
}

static void spoil(const host_t *h, test_given_t *g, bridge_artifact_t *a)
{
    if (!strcmp(h->arg, "kinditem"))
        g->lists[0].item = (enum bridge_setting_kind)6;
    if (!strcmp(h->arg, "itemzero"))
        g->lists[1].item = (enum bridge_setting_kind)0;
    if (!strcmp(h->arg, "nullitems"))
        g->lists[1].items = nullptr;
    if (!strcmp(h->arg, "nulllist"))
        g->s[6].v.l = nullptr;
    if (!strcmp(h->arg, "nulltext"))
        g->names[1].s = nullptr;
    if (!strcmp(h->arg, "unset"))
        a->cfg.settings = nullptr;
    if (!strcmp(h->arg, "room"))
        a->cfg.scratch = 64;
    if (!strcmp(h->arg, "none"))
        a->cfg.setting_count = 0;
}

static void state_given(bridge_artifact_t *a, const char *identity,
    const bridge_setting_t *s, uint32_t count)
{
    host_state_plain(a, identity, nullptr);
    host_name_module(a, "given");
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    a->cfg.settings = s;
    a->cfg.setting_count = count;
}

static void reload_given(host_t *h, test_given_t *g)
{
    bridge_artifact_t a;

    g->s[3].v.s = "again";
    state_given(&a, "give:given@0.2.0", &g->s[3], 2);
    host_reload(h, &a);
    host_run_frames(h, 1);
}

void test_give_settings(host_t *h)
{
    test_given_t g;
    bridge_artifact_t a;

    fill(&g);
    if (host_open(h))
        return;
    state_given(&a, "give:given@0.1.0", g.s, 9);
    spoil(h, &g, &a);
    host_load(h, &a);
    host_run_frames(h, 1);
    if (!strcmp(h->arg, "reload"))
        reload_given(h, &g);
    host_close(h);
}
