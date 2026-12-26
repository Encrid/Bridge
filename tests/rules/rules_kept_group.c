/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** A list of 2 or 3 loaded modules is reloaded, in each order of the list. The
** modules declare or find the type pb:T, and declare the type pb:H, which has
** a field of it. The new ones can give pb:T a second field. The order of the
** list changes nothing: each order has the same answer, the same reason and
** the same world after it: docs/extern/bridge.h.md, *bridge_reload*.
*/
constexpr uint32_t GROUP = 3;
constexpr uint32_t GROUP_TURNS = 6;

static const char *const IDENTITIES[GROUP] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0" };
static const char *const FILES[GROUP] = { "planned", "planned-two",
    "planned-three" };
static const uint8_t TURNS[GROUP_TURNS][GROUP] = { { 0, 1, 2 }, { 1, 0, 2 },
    { 2, 1, 0 }, { 0, 2, 1 }, { 1, 2, 0 }, { 2, 0, 1 } };

enum group_way { GROUP_NONE, GROUP_FINDS, GROUP_DECLARES };

/* What a module does with pb:T, the layout that it knows, and pb:H. */
typedef struct {
    enum group_way way;
    bool wide;
    bool nested;
} group_state_t;

/*
** The states of each module before and after, the modules in the order of
** their load, how many of them the list holds, and which names it has wrong.
*/
typedef struct {
    group_state_t state[2][GROUP];
    uint32_t order[GROUP];
    uint32_t count;
    uint32_t odd;
} group_t;

typedef struct {
    int gave;
    char why[PLAN_LINE];
    uint64_t sum;
    uint32_t value[2];
} group_end_t;

static void draw(group_t *g, rules_rng_t *r)
{
    const uint32_t wide = rules_below(r, 4);

    memcpy(g->order, (uint32_t[GROUP]){ 0, 1, 2 }, sizeof(g->order));
    for (uint32_t i = 0; i < GROUP; i++) {
        const uint32_t k = i + rules_below(r, GROUP - i);
        const uint32_t was = g->order[i];

        g->order[i] = g->order[k];
        g->order[k] = was;
        for (uint32_t n = 0; n < 2; n++)
            g->state[n][i] = (group_state_t){ rules_below(r, 3),
                n && (wide > 1 || (wide && rules_below(r, 2))),
                !rules_below(r, 4) };
    }
    g->state[0][0].way = GROUP_DECLARES;
    g->count = 2 + rules_below(r, 2);
    g->odd = rules_below(r, 8) ? 0 : 1 + rules_below(r, 3);
}

/*
** The modules start in the order of their load. One that gives pb:T another
** layout is refused if a module holds the type as it is: one that is not in
** the list, or one that started before it.
*/
static bool fits(const group_t *g)
{
    bool wide = false;
    bool held = false;

    for (uint32_t i = g->count; i < GROUP; i++)
        held = held || g->state[0][i].way || g->state[0][i].nested;
    for (uint32_t i = 0; i < g->count; i++) {
        const group_state_t *s = &g->state[1][i];

        if (s->way == GROUP_DECLARES && s->wide != wide) {
            if (held)
                return (false);
            wide = s->wide;
        }
        if (s->nested && s->wide != wide)
            return (false);
        held = held || s->way || s->nested;
    }
    return (!g->odd);
}

static void state(const group_t *g, uint32_t i, bool after, plan_t *p,
    plan_module_t *m)
{
    static const char *const GRANTS[2] = { "pb:T", "pb:H" };
    const group_state_t *s = &g->state[after][i];
    const uint32_t k = g->order[i];

    *p = (plan_t){};
    *m = (plan_module_t){ .identity = IDENTITIES[k], .file = FILES[k],
        .grants = GRANTS, .grant_count = k == 1 ? 0 : 2, .guarded = true,
        .reload = after };
    if (s->way == GROUP_FINDS)
        plan_add(p, "f pb:T 0");
    if (s->way == GROUP_DECLARES)
        plan_add(p, s->wide ? "t 1 1 8 4 pb:T { uint32_t a; uint32_t b; }"
            : "t 1 1 4 4 pb:T { uint32_t a; }");
    if (s->nested)
        plan_add(p, "t 1 1 %u 4 pb:H { T v; }", s->wide ? 8 : 4);
    if (after && g->odd >> i & 1)
        m->identity = i ? "px:none@0.1.0" : "py:none@0.1.0";
}

static bool open_world(plan_world_t *w, const group_t *g, uint64_t *id)
{
    static const uint32_t SEVEN = 7;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &SEVEN };
    static plan_t p;
    plan_module_t m;
    bool ok = !plan_open(w);

    for (uint32_t i = 0; ok && i < GROUP; i++) {
        state(g, i, false, &p, &m);
        ok = !plan_load(w, &p, &m);
    }
    e.type = plan_find_type(w->h.w, "pb:T");
    ok = ok && !bridge_spawn(w->h.w, IDENTITIES[g->order[0]], &e.id, 1)
        && !bridge_write(w->h.w, IDENTITIES[g->order[0]], &e, 1);
    *id = e.id;
    return (ok);
}

/* The turn names the place in the list of each module of it. */
static bool try_turn(const group_t *g, const uint8_t *turn, group_end_t *end,
    rules_try_t *t)
{
    static plan_stated_t made[GROUP];
    static plan_t p[GROUP];
    plan_world_t w = {};
    bridge_artifact_t a[GROUP];
    plan_module_t m;
    uint64_t id;
    bool ok = open_world(&w, g, &id) || kept_fail(t, "no world: %s",
        plan_heard.error);

    *end = (group_end_t){};
    for (uint32_t i = 0; ok && i < g->count; i++) {
        state(g, turn[i], true, &p[i], &m);
        plan_state(&made[i], &w, &p[i], &m);
        a[i] = made[i].a;
    }
    plan_forget();
    if (ok)
        end->gave = bridge_reload(w.h.w, a, g->count);
    memcpy(end->why, plan_heard.error, sizeof(end->why));
    ok = ok && ((!bridge_run_phase(w.h.w, "update")
        && !bridge_checksum(w.h.w, &end->sum)) || kept_fail(t, "no phase after the group: %s", plan_heard.error));
    if (ok && plan_find_type(w.h.w, "pb:T") != UINT32_MAX)
        (void)bridge_read_value(w.h.w, id, plan_find_type(w.h.w, "pb:T"),
            (bridge_buffer_t){ end->value, sizeof(end->value) });
    plan_close(&w);
    return (ok);
}

/* A module that declares pb:T after the reload keeps the value of the row. */
static bool judge(const group_t *g, const group_end_t *end, bool fit,
    rules_try_t *t)
{
    bool stays = !fit;

    for (uint32_t i = 0; i < GROUP; i++)
        stays = stays || g->state[i < g->count][i].way == GROUP_DECLARES;
    if (!end->gave != fit)
        return (kept_fail(t, "a group of %u gives %d, and not %d: %s",
            g->count, end->gave, !fit, end->why));
    return (!stays || (end->value[0] == 7 && !end->value[1])
        || kept_fail(t, "after a group that gives %d, the value is %u and "
            "%u", end->gave, end->value[0], end->value[1]));
}

bool rules_kept_group(rules_rng_t *r, rules_try_t *t)
{
    static uint32_t seen[2];
    static group_end_t end[2];
    group_t g = {};
    bool fit;
    bool ok;

    draw(&g, r);
    fit = fits(&g);
    ok = try_turn(&g, TURNS[0], &end[0], t) && judge(&g, &end[0], fit, t);
    for (uint32_t i = 1; ok && i < (g.count == 2 ? 2 : GROUP_TURNS); i++)
        ok = try_turn(&g, TURNS[i], &end[1], t) && ((end[0].gave
            == end[1].gave && !strcmp(end[0].why, end[1].why)
            && end[0].sum == end[1].sum && !memcmp(end[0].value,
            end[1].value, sizeof(end[0].value))) || kept_fail(t, "the order "
            "%u of a group gives %d with the sum %llu: %s, and the first one "
            "%d with %llu: %s", i, end[1].gave,
            (unsigned long long)end[1].sum, end[1].why, end[0].gave,
            (unsigned long long)end[0].sum, end[0].why));
    seen[fit]++;
    rules_need("a group that is refused in each order", seen[0]);
    rules_need("a group that is taken in each order", seen[1]);
    return (ok);
}
