/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

constexpr uint32_t RANGES_MOST = 8;

typedef struct {
    bridge_range_t g[RANGES_MOST];
    uint32_t count;
    char want[96];
} ranges_t;

/*
** Makes ranges that often start at 1 id, as they have 8 places to start. The
** name of the second one is as long as a name can be.
*/
static void make(ranges_t *g, rules_rng_t *r)
{
    static char LONG[BRIDGE_IDENTITY_MOST + 1] = "zz:";

    *g = (ranges_t){ .count = 2 + rules_below(r, RANGES_MOST - 1) };
    for (uint32_t i = 0; i < g->count; i++)
        g->g[i] = (bridge_range_t){ nullptr, 1 + 32 * rules_below(r, 8),
            1 + rules_below(r, 48) };
    g->g[0].module = "pa:one";
    memset(LONG + 3, 'a', BRIDGE_IDENTITY_MOST - 3);
    g->g[1].module = LONG;
}

/* The place in the list of the range that is number n by first id, place. */
static uint32_t get_nth(const ranges_t *g, uint32_t n)
{
    uint32_t before;

    for (uint32_t i = 0; i < g->count; i++) {
        before = 0;
        for (uint32_t k = 0; k < g->count; k++)
            before += g->g[k].first < g->g[i].first
                || (g->g[k].first == g->g[i].first && k < i);
        if (before == n)
            return (i);
    }
    return (g->count);
}

/* The text names the first 2 neighbours that share an id. */
static void state_want(ranges_t *g)
{
    uint32_t a;
    uint32_t b;

    for (uint32_t n = 0; n + 1 < g->count && !g->want[0]; n++) {
        a = get_nth(g, n);
        b = get_nth(g, n + 1);
        if (g->g[a].first + g->g[a].count > g->g[b].first)
            snprintf(g->want, sizeof(g->want), "[ranges] ranges %u and %u "
                "share the id %u", a < b ? a : b, a < b ? b : a,
                g->g[b].first);
    }
}

/* A module that spawns nothing takes no id of its range, so it loads. */
static bool load_barren(plan_world_t *w, uint32_t split, rules_try_t *t)
{
    const plan_module_t m = { .identity = "pa:one@0.1.0", .file = "planned",
        .guarded = true, .spawns = BRIDGE_NONE, .split = split };
    const plan_t p = {};

    return (!plan_load(w, &p, &m) || kept_fail(t, "a module of a range that "
        "spawns nothing, of %u slices: %s", split, plan_heard.error));
}

static bool judge(const ranges_t *g, rules_try_t *t, bool unset)
{
    plan_world_t w = {};

    plan_forget();
    host_init(&w.h);
    w.h.cfg.backend_count = 1;
    w.h.cfg.ranges = g->g;
    w.h.cfg.range_count = g->count;
    if (unset)
        w.h.cfg.budget.entities = 0;
    w.h.w = bridge_create(&w.h.cfg, plan_hear, nullptr);
    if (!w.h.w != (g->want[0] != '\0') || strcmp(plan_heard.error, g->want)
        || plan_heard.count > 1)
        (void)kept_fail(t, "%u ranges, entities %s: '%s' and %u records, "
            "and the rule says '%s'", g->count, unset ? "unset" : "stated",
            plan_heard.error, plan_heard.count, g->want);
    else if (w.h.w)
        (void)load_barren(&w, 1 + g->count % 3, t);
    plan_close(&w);
    return (!t->why[0]);
}

/*
** Bridge names the first 2 ranges that share an id, by their first id and
** then by their place in the list, on each system. With [budget] entities
** unset, the one record names that key, and no range.
*/
bool rules_ranges(rules_try_t *t)
{
    rules_rng_t r = { t->seed ^ 0x8ebc6af09c88c6e3ull };
    ranges_t g;

    for (uint32_t i = 0; i < 24 && !t->why[0]; i++) {
        make(&g, &r);
        if (i % 4)
            state_want(&g);
        else
            snprintf(g.want, sizeof(g.want), "[budget] entities is unset");
        (void)judge(&g, t, i % 4 == 0);
    }
    return (!t->why[0]);
}
