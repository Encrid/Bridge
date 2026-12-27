/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include <stdlib.h>

#include "rules_kept.h"

constexpr uint32_t RANGES_MOST = 8;
constexpr uint32_t RANGES_IDS = 6;

static const char ME[] = "pa:one@0.1.0";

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
    const plan_module_t m = { .identity = ME, .file = "planned",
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

static void set_range(host_t *h, void *ud)
{
    h->cfg.ranges = ud;
    h->cfg.range_count = ud ? 1 : 0;
}

/*
** The image of a world whose entities came to their table from the one at
** first on, and then went in 1 barrier.
*/
static rules_bytes_t live(bridge_range_t *range, uint32_t first,
    rules_try_t *t)
{
    static const uint32_t value = 7;
    const plan_module_t m = { .identity = ME, .file = "planned",
        .spawns = RANGES_IDS };
    plan_world_t w = { .set = set_range, .ud = range };
    uint64_t ids[RANGES_IDS];
    bridge_edit_t e[2][RANGES_IDS];
    rules_bytes_t image = {};
    plan_t p = {};
    uint32_t type;

    plan_add(&p, "t 1 %u 4 4 pa:T { uint32_t v; }", BRIDGE_TABLE);
    if (plan_open(&w) || plan_load(&w, &p, &m)
        || bridge_spawn(w.h.w, ME, ids, RANGES_IDS)) {
        kept_fail(t, "no world: %s", plan_heard.error);
        plan_close(&w);
        return (image);
    }
    type = plan_find_type(w.h.w, "pa:T");
    for (uint32_t i = 0; i < RANGES_IDS; i++) {
        e[0][i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, type,
            ids[(first + i) % RANGES_IDS], &value };
        e[1][i] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, ids[i], nullptr };
    }
    if (!bridge_write(w.h.w, ME, e[0], RANGES_IDS)
        && !bridge_write(w.h.w, ME, e[1], RANGES_IDS))
        image = rules_take(w.h.w, -1);
    plan_close(&w);
    return (image);
}

/*
** Equal states give equal bytes: *bridge_take_image*. Where an entity was in
** its table is no part of the state after it went, with a range or without.
*/
static bool judge_gone(rules_rng_t *r, bool ranged, rules_try_t *t)
{
    bridge_range_t range = { "pa:one", 8, 2 * RANGES_IDS
        + rules_below(r, 4) };
    rules_bytes_t is[2];
    bool ok;

    is[0] = live(ranged ? &range : nullptr, 0, t);
    is[1] = live(ranged ? &range : nullptr, 1 + rules_below(r, RANGES_IDS
        - 1), t);
    ok = is[0].len > 0 && is[1].len > 0 && rules_same(is[0], is[1], t,
        "2 worlds whose entities all went");
    free(is[0].at);
    free(is[1].at);
    return (ok || kept_fail(t, "no image: %s", plan_heard.error));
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
    return (!t->why[0] && judge_gone(&r, true, t)
        && judge_gone(&r, false, t));
}
