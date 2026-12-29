/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_schedule.h"

/*
** A list of 2 or 3 loaded modules is reloaded, in each order of the list. The
** modules declare pb:T0, or find it in init or in a phase, and declare the
** type pb:H, which has a field of it. The new ones can give pb:T0 a second
** field, and a wrong one states it 2 ways. A list can name a module twice, and
** each of the two has another fault. The order of the list changes nothing:
** each order has the same answer, the same reason and the same world after it:
** docs/extern/bridge.h.md, *bridge_reload*.
** Each module takes bytes of its share, and its new version states a larger one
** and takes bytes of that. The systems of 2 modules have a pair of the
** deployment, and run in that order after the group too.
*/
constexpr uint32_t GROUP = 3;
constexpr uint32_t GROUP_TURNS = 6;

static const char *const IDENTITIES[GROUP] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0" };
static const char *const MISSING[2] = { "ab:none@0.1.0", "aa:none@0.1.0" };
static const char *const FILES[GROUP] = { "planned", "planned-two",
    "planned-three" };
static const uint8_t TURNS[GROUP_TURNS][GROUP] = { { 0, 1, 2 }, { 1, 0, 2 },
    { 2, 1, 0 }, { 0, 2, 1 }, { 1, 2, 0 }, { 2, 0, 1 } };

enum group_way { GROUP_NONE, GROUP_FINDS, GROUP_DECLARES };

/*
** What a module does with pb:T0, if it finds it in a phase, the layout that it
** knows, if it states the other one too, if it declares pb:H, and if it does
** that before pb:T0, with the first layout.
*/
typedef struct {
    enum group_way way;
    bool late;
    bool wide;
    bool both;
    bool nested;
    bool early;
} group_state_t;

/*
** The states of each module before and after, the modules in the order of
** their load, how many of them the list holds, which names it has wrong or
** not at all, and if it names the first one again. The module who is the one
** that is refused. The world can take its image of before the first phase after
** that phase, so no find of a phase is left.
*/
typedef struct {
    group_state_t state[2][GROUP];
    uint32_t order[GROUP];
    uint32_t count;
    uint32_t odd;
    bool blank;
    bool twice;
    bool old;
    bool back;
    uint32_t first;
    uint32_t who;
    int64_t share[2][GROUP];
    uint32_t pair[2];
} group_t;

typedef struct {
    int gave;
    char why[PLAN_LINE];
    uint32_t acts;
    uint32_t last;
    uint64_t sum;
    uint32_t value[2];
    uint64_t held;
} group_end_t;

/* Before the reload, no module can find pb:T0 in init, or nest it, too early. */
static void draw(group_t *g, rules_rng_t *r)
{
    const uint32_t wide = rules_below(r, 4);

    memcpy(g->order, (uint32_t[GROUP]){ 0, 1, 2 }, sizeof(g->order));
    g->first = GROUP;
    for (uint32_t i = 0; i < GROUP; i++) {
        const uint32_t k = i + rules_below(r, GROUP - i);
        const uint32_t was = g->order[i];

        g->order[i] = g->order[k];
        g->order[k] = was;
        for (uint32_t n = 0; n < 2; n++)
            g->state[n][i] = (group_state_t){ rules_below(r, 3),
                rules_below(r, 2), n && (wide > 1 || (wide
                && rules_below(r, 2))), n && !rules_below(r, 6),
                !rules_below(r, 4), n && rules_below(r, 2) };
        if (i == GROUP - 1 && g->first == GROUP)
            g->state[0][i].way = GROUP_DECLARES;
        if (g->state[0][i].way == GROUP_DECLARES && g->first == GROUP)
            g->first = i;
        g->state[0][i].late |= g->first > i;
        g->state[0][i].nested &= g->first <= i;
    }
    g->count = 2 + rules_below(r, 2);
    g->odd = rules_below(r, 8) ? 0 : 1 + rules_below(r, 3);
    g->blank = rules_below(r, 2);
    g->twice = g->count == 2 && !rules_below(r, 6);
    g->old = rules_below(r, 2);
    for (uint32_t i = 0; i < GROUP; i++) {
        g->share[0][i] = 8 + 8 * rules_below(r, 9);
        g->share[1][i] = g->share[0][i] + 8 * rules_below(r, 9);
    }
    g->pair[0] = rules_below(r, GROUP);
    g->pair[1] = (g->pair[0] + 1 + rules_below(r, GROUP - 1)) % GROUP;
}

/*
** The first module finds pb:T0 in a phase, before another one declares it. A
** world that goes back undoes that phase, and the new version of the first
** module finds pb:T0 in its init. In the other worlds the declarer changes it:
** one that declares pb:H first holds pb:T0 as it was, so it is refused.
*/
static void find_first(group_t *g, uint32_t turn)
{
    g->back = turn % 2;
    g->first = g->state[0][1].way == GROUP_DECLARES ? 1 : 2;
    g->state[0][g->first].way = GROUP_DECLARES;
    for (uint32_t i = 0; i < GROUP; i++) {
        g->state[0][i].late |= g->first > i;
        g->state[0][i].nested &= g->first <= i;
    }
    g->state[0][0].way = GROUP_FINDS;
    g->state[1][0].way = GROUP_FINDS;
    g->state[1][0].late = false;
    if (g->back)
        return;
    g->state[1][0].nested = false;
    g->state[1][g->first] = (group_state_t){ .way = GROUP_DECLARES,
        .nested = turn, .wide = true, .early = turn };
    g->state[1][GROUP - g->first].nested &= !turn;
    g->count = GROUP;
    g->odd = 0;
    g->twice = false;
}

static void set_share(bridge_module_config_t *cfg, void *ud)
{
    cfg->persistent = *(int64_t *)ud;
}

/* What module i does with pb:T0 at the time of the reload. */
static enum group_way get_way(const group_t *g, uint32_t i)
{
    const group_state_t *s = &g->state[0][i];

    return (g->back && s->late && s->way == GROUP_FINDS ? GROUP_NONE
        : s->way);
}

/* A module that uses pb:T0, or its field in pb:H, and did not declare it. */
static bool waits(const group_t *g, uint32_t i)
{
    const enum group_way way = get_way(g, i);

    return (way == GROUP_FINDS || (way == GROUP_NONE
        && g->state[0][i].nested));
}

/*
** The modules start in the order of their load. One that waits starts after the
** last one of the list that declared pb:T0.
*/
static void line_up(const group_t *g, uint32_t *line)
{
    uint32_t last = 0;
    uint32_t n = 0;

    for (uint32_t i = 0; i < g->count; i++)
        last = g->state[0][i].way == GROUP_DECLARES ? i : last;
    for (uint32_t i = 0; i < g->count; i++) {
        if (i < last && waits(g, i))
            continue;
        line[n++] = i;
        for (uint32_t k = 0; i == last && k < last; k++)
            if (waits(g, k))
                line[n++] = k;
    }
}

/*
** One that gives pb:T0 another layout is refused if a module holds the type as
** it is: one that is not in the list, or one that started before it.
*/
static bool fits(group_t *g)
{
    uint32_t line[GROUP] = {};
    bool wide = false;
    bool held = false;

    line_up(g, line);
    for (uint32_t i = g->count; i < GROUP; i++)
        held = held || get_way(g, i) || g->state[0][i].nested;
    for (uint32_t i = 0; i < g->count; i++) {
        const group_state_t *s = &g->state[1][line[i]];

        g->who = line[i];
        if (s->nested && s->early && wide)
            return (false);
        if (s->way == GROUP_DECLARES && (s->both || (s->wide != wide
            && (held || (s->nested && s->early)))))
            return (false);
        if (s->way == GROUP_DECLARES)
            wide = s->wide;
        if (s->nested && !s->early && s->wide != wide)
            return (false);
        held = held || (s->way && (s->way == GROUP_DECLARES || !s->late))
            || s->nested;
    }
    return (true);
}

static void state(group_t *g, uint32_t i, bool after, plan_t *p,
    plan_module_t *m)
{
    static const char *const GRANTS[2] = { "pb:T0", "pb:H" };
    static const char *const LAID[2] = {
        "t 1 1 4 4 pb:T0 { uint32_t a; }",
        "t 1 1 8 4 pb:T0 { uint32_t a; uint32_t b; }" };
    const group_state_t *s = &g->state[after][i];
    const uint32_t k = g->order[i];
    const int64_t more = g->share[after][i] - (after ? g->share[0][i] : 0);

    *p = (plan_t){};
    *m = (plan_module_t){ .identity = IDENTITIES[k], .file = FILES[k],
        .grants = GRANTS, .grant_count = k == 1 ? 0 : 2, .guarded = true,
        .reload = after, .state = set_share, .ud = &g->share[after][i] };
    if (after)
        plan_add(p, "y pb:T0");
    if (more)
        plan_add(p, "m %u 0", (uint32_t)more);
    if (s->nested && s->early)
        plan_add(p, "t 1 1 4 4 pb:H { T0 v; }");
    if (s->way == GROUP_FINDS)
        plan_add(p, s->late ? "g 1 pb:T 0 0" : "f pb:T0 0");
    if (s->way == GROUP_DECLARES)
        plan_add(p, "%s", LAID[s->wide]);
    if (s->way == GROUP_DECLARES && s->both)
        plan_add(p, "%s", LAID[!s->wide]);
    if (s->nested && !s->early)
        plan_add(p, "t 1 1 %u 4 pb:H { T0 v; }", s->wide ? 8 : 4);
    plan_add(p, "s update - - -");
    if (after && g->odd >> i & 1)
        m->identity = MISSING[i];
}

static bool open_world(plan_world_t *w, group_t *g, uint64_t *id)
{
    static const uint32_t SEVEN = 7;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &SEVEN };
    static plan_t p;
    rules_bytes_t b = {};
    plan_module_t m;
    bool ok = !plan_open(w);

    for (uint32_t i = 0; ok && i < GROUP; i++) {
        state(g, i, false, &p, &m);
        ok = !plan_load(w, &p, &m);
    }
    e.type = plan_find_type(w->h.w, "pb:T0");
    b = ok && g->back ? rules_take(w->h.w, -1) : b;
    ok = ok && !bridge_run_phase(w->h.w, "update")
        && (!g->back || !bridge_apply_image(w->h.w, b.at, (uint64_t)b.len))
        && !bridge_spawn(w->h.w, IDENTITIES[g->order[g->first]], &e.id, 1)
        && !bridge_write(w->h.w, IDENTITIES[g->order[g->first]], &e, 1);
    free(b.at);
    *id = e.id;
    return (ok);
}

/* The turn names the place in the list of each module of it. */
static bool try_turn(group_t *g, const uint8_t *turn, group_end_t *end,
    rules_try_t *t)
{
    static const char *const SYSTEMS[GROUP] = { "pa:one:sa", "pb:two:sa",
        "pc:three:sa" };
    const bridge_order_t pair = { SYSTEMS[g->pair[0]], SYSTEMS[g->pair[1]] };
    static plan_stated_t made[GROUP];
    static plan_t p[GROUP];
    plan_world_t w = { .order = &pair, .order_count = 1 };
    bridge_artifact_t a[GROUP];
    bridge_budget_t used = {};
    const uint32_t count = g->count + g->twice;
    plan_module_t m;
    uint64_t id;
    bool ok = open_world(&w, g, &id) || kept_fail(t, "no world: %s",
        plan_heard.error);

    *end = (group_end_t){};
    for (uint32_t i = 0; ok && i < count; i++) {
        state(g, turn[i] % g->count, true, &p[i], &m);
        plan_state(&made[i], &w, &p[i], &m);
        a[i] = made[i].a;
        if (g->blank && g->odd >> turn[i] % g->count & 1)
            a[i].cfg.identity = nullptr;
        if (g->twice && turn[i] == 2)
            a[i].backend = "none";
        else if ((g->twice && !turn[i])
            || (g->old && g->odd && !(g->odd >> turn[i] % g->count & 1)))
            a[i].cfg.abi++;
    }
    plan_forget();
    if (ok)
        end->gave = bridge_reload(w.h.w, a, count);
    memcpy(end->why, plan_heard.error, sizeof(end->why));
    end->acts = plan_count_said("acts", "");
    end->last = plan_count_said("acts", IDENTITIES[g->order[g->who]]);
    ok = ok && ((!bridge_run_phase(w.h.w, "update")
        && !bridge_checksum(w.h.w, &end->sum)) || kept_fail(t, "no phase "
            "after the group: %s", plan_heard.error));
    ok = ok && (schedule_place(IDENTITIES[g->pair[0]], "sa")
        < schedule_place(IDENTITIES[g->pair[1]], "sa") || kept_fail(t,
            "after a group that gives %d, '%s' does not run before '%s'",
            end->gave, pair.before, pair.after));
    (void)bridge_usage(w.h.w, &used, nullptr);
    end->held = used.persistent;
    if (ok && plan_find_type(w.h.w, "pb:T0") != UINT32_MAX)
        (void)bridge_read_value(w.h.w, id, plan_find_type(w.h.w, "pb:T0"),
            (bridge_buffer_t){ end->value, sizeof(end->value) });
    plan_close(&w);
    return (ok);
}

/*
** The modules of the list that the world has come first, in the order of their
** load, and then the others by their names. The first one with a fault is named.
*/
static const char *name_odd(const group_t *g)
{
    const uint32_t odd = g->odd & ((1u << g->count) - 1);

    for (uint32_t i = 0; g->old && i < g->count; i++)
        if (!(odd >> i & 1))
            return (IDENTITIES[g->order[i]]);
    return (odd & 2 ? MISSING[1] : MISSING[0]);
}

/*
** The reason names the module that is refused, or the one that is there twice.
** A module that declares pb:T0 after the reload keeps the value of the row.
** Each module that starts says "acts", also the one that is refused in its init.
*/
static bool judge(const group_t *g, const group_end_t *end, bool fit,
    rules_try_t *t)
{
    bool stays = !fit;
    uint64_t held = 0;

    for (uint32_t i = 0; i < GROUP; i++)
        held += (uint64_t)g->share[fit && i < g->count][i];
    if (!end->gave == fit && end->held != held)
        return (kept_fail(t, "after a group that gives %d, the shares have "
            "%llu bytes, and not %llu", end->gave,
            (unsigned long long)end->held, (unsigned long long)held));
    for (uint32_t i = 0; i < GROUP; i++)
        stays = stays || g->state[i < g->count][i].way == GROUP_DECLARES;
    if (!end->gave != fit)
        return (kept_fail(t, "a group of %u gives %d, and not %d: %s",
            g->count, end->gave, !fit, end->why));
    if (!fit && !g->odd && (!strstr(end->why, IDENTITIES[g->order[g->who]])
        || !strstr(end->why, "twice") == g->twice))
        return (kept_fail(t, "the reason of a group does not name '%s': %s",
            IDENTITIES[g->order[g->who]], end->why));
    if (g->odd && !g->blank && !g->twice && !strstr(end->why, name_odd(g)))
        return (kept_fail(t, "the reason of a group does not name '%s': %s",
            name_odd(g), end->why));
    if (fit ? end->acts != g->count : !g->odd && !g->twice && end->last != 1)
        return (kept_fail(t, "a group of %u gives %d, %u modules act, and the "
            "last one that starts does so %u times", g->count, end->gave,
            end->acts, end->last));
    return (!stays || (end->value[0] == 7 && !end->value[1])
        || kept_fail(t, "after a group that gives %d, the value is %u and "
            "%u", end->gave, end->value[0], end->value[1]));
}

/*
** 2 modules declare the config of the second one, and a group gives that type
** 1 more field. It stays the config of that module, so no other module can
** have it: docs/extern/bridge.h.md, *Settings*.
*/
static bool try_config(bool turned, rules_try_t *t)
{
    static const char *const GRANTS[1] = { "pb:Set" };
    static plan_stated_t made[2];
    static plan_t p[2];
    plan_world_t w = {};
    bridge_artifact_t a[2];
    bool ok = !plan_open(&w);

    for (uint32_t i = 0; i < 2; i++)
        plan_add(&p[i], i ? "t 1 5 12 4 pb:Set { bridge_text_t plan[1]; "
            "uint32_t more; }" : "t 1 5 8 4 pb:Set { bridge_text_t plan[1]; "
            "}");
    for (uint32_t i = 0; ok && i < 5; i++) {
        const uint32_t k = i == 4 ? 2 : (i % 2) ^ turned;
        const plan_module_t m = { .identity = IDENTITIES[k],
            .file = FILES[k], .grants = GRANTS, .grant_count = k != 1,
            .guarded = true, .reload = i > 1 && i < 4,
            .config = k ? GRANTS[0] : nullptr };

        if (i == 2 || i == 3) {
            plan_state(&made[i - 2], &w, &p[1], &m);
            a[i - 2] = made[i - 2].a;
        } else
            ok = plan_load(&w, &p[i / 4], &m) == i / 4;
        if (i == 3)
            ok = !bridge_reload(w.h.w, a, 2);
    }
    ok = (ok && plan_said("which is already the settings of module"))
        || kept_fail(t, "a config of 2 modules after a group: %s",
            plan_heard.error);
    p[0].count = 0;
    p[1].count = 0;
    plan_close(&w);
    return (ok);
}

/*
** The first of 2 modules found pb:T0, which the second one declares, and the
** type of the second one has a field of a type of the first, and then one of
** its own type. The 2 wait for each other, so they start in the order of their
** load, and the type of the first can change. The third module, which declares
** pb:T0 too, is loaded before them. The first one finds it in its init, or
** late, in a phase. When the second one declares the type of the field too, as
** its own, it does not wait, and pb:T0 can change too, as the third one then
** declares nothing.
*/
static bool try_ring(bool turned, bool late, bool own, rules_try_t *t)
{
    static const char *const GRANTS[3] = { "pb:T0", "pb:In", "pb:Out" };
    static plan_stated_t made[2];
    static plan_t p[5];
    plan_world_t w = {};
    bridge_artifact_t a[2];
    bool ok = !plan_open(&w);

    for (uint32_t i = 0; ok && i < 5; i++) {
        const uint32_t k = i < 3 ? (i + 2) % 3 : i - 3;
        const plan_module_t m = { .identity = IDENTITIES[k], .file = FILES[k],
            .grants = GRANTS, .grant_count = k == 1 ? 0 : 3, .guarded = true,
            .reload = i > 2 };

        p[i] = (plan_t){};
        if (k == 1 || (k && !own))
            plan_add(&p[i], own && i > 2 ? "t 1 1 8 4 pb:T0 { uint32_t a; "
                "uint32_t b; }" : "t 1 1 4 4 pb:T0 { uint32_t a; }");
        else if (!k)
            plan_add(&p[i], (own ? i < 3 : late) ? "g 1 pb:T 0 0"
                : "f pb:T0 0");
        if (!k || (k == 1 && own))
            plan_add(&p[i], i > 2 ? "t 1 1 8 4 pb:In { uint32_t a; "
                "uint32_t b; }" : "t 1 1 4 4 pb:In { uint32_t a; }");
        if (k == 1)
            plan_add(&p[i], "t 1 1 4 4 pb:Own { uint32_t a; }");
        if (k == 1)
            plan_add(&p[i], "t 1 1 %u 4 pb:Out { In v; Own w; }", i > 2 ? 12
                : 8);
        plan_add(&p[i], "s update - - -");
        if (i < 3)
            ok = !plan_load(&w, &p[i], &m) && !bridge_run_phase(w.h.w,
                "update");
        else {
            plan_state(&made[i - 3], &w, &p[i], &m);
            a[(i - 3) ^ turned] = made[i - 3].a;
        }
    }
    ok = (ok && !bridge_reload(w.h.w, a, 2)) || kept_fail(t, "2 modules that "
        "wait for each other: %s", plan_heard.error);
    plan_close(&w);
    return (ok);
}

/* Each world of an odd turn goes back, and the first 2 others are aimed too. */
bool rules_kept_group(uint32_t turn, rules_rng_t *r, rules_try_t *t)
{
    static uint32_t seen[2];
    static uint32_t led;
    static group_end_t end[2];
    group_t g = {};
    bool fit;
    bool ok;

    if (!try_config(rules_below(r, 2), t) || !try_ring(rules_below(r, 2),
        rules_below(r, 2), false, t) || !try_ring(rules_below(r, 2), false,
        true, t))
        return (false);
    draw(&g, r);
    if (turn % 2 || turn < 3)
        find_first(&g, turn);
    fit = fits(&g) && !g.odd && !g.twice;
    g.who = g.twice ? 0 : g.who;
    ok = try_turn(&g, TURNS[0], &end[0], t) && judge(&g, &end[0], fit, t);
    for (uint32_t i = 1; ok && i < (g.count + g.twice == 2 ? 2 : GROUP_TURNS); i++)
        ok = try_turn(&g, TURNS[i], &end[1], t) && ((end[0].gave
            == end[1].gave && !strcmp(end[0].why, end[1].why)
            && end[0].sum == end[1].sum && !memcmp(end[0].value,
            end[1].value, sizeof(end[0].value))) || kept_fail(t, "the order "
            "%u of a group gives %d with the sum %llu: %s, and the first one "
            "%d with %llu: %s", i, end[1].gave,
            (unsigned long long)end[1].sum, end[1].why, end[0].gave,
            (unsigned long long)end[0].sum, end[0].why));
    seen[fit]++;
    led += fit && g.first && get_way(&g, 0) && g.first < g.count
        && g.state[1][g.first].way == GROUP_DECLARES
        && g.state[1][g.first].wide;
    rules_need("a group that is refused in each order", seen[0]);
    rules_need("a group that is taken in each order", seen[1]);
    rules_need("a type that changes, and was found before it was there", led);
    return (ok);
}
