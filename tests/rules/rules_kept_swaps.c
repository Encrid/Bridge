/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** A reload gives some types a field with a reference, takes it from others,
** and moves some to other storage layouts. It fits if the references that all
** entities have after it fit in [budget] references, whatever the order of the
** types: docs/extern/bridge_abi.h.md, *When a type changes*.
*/
constexpr uint32_t SWAPS_TYPES = 5;
constexpr uint32_t SWAPS_IDS = 6;
constexpr uint32_t SWAPS_WORLDS = 8;

static const char ME[] = "pa:one@0.1.0";
static const char *const NAMES[SWAPS_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3", "pa:T4" };
static const char *const FIELDS[SWAPS_TYPES] = { "pa:T0.who", "pa:T1.who",
    "pa:T2.who", "pa:T3.who", "pa:T4.who" };

typedef struct {
    enum bridge_storage storage;
    bool ref;
} swaps_type_t;

typedef struct {
    plan_world_t w;
    swaps_type_t type[2][SWAPS_TYPES];
    uint64_t ids[SWAPS_IDS];
    bool has[SWAPS_IDS][SWAPS_TYPES];
    uint32_t value[SWAPS_IDS][SWAPS_TYPES][4];
    uint32_t held[SWAPS_TYPES];
    uint32_t need[2];
    uint32_t moves;
    uint32_t budget;
} swaps_t;

static void set_budget(host_t *h, void *ud)
{
    const swaps_t *s = ud;

    h->cfg.budget.references = s->budget;
    h->cfg.budget.sparse_sets = 2 * SWAPS_TYPES;
    h->cfg.budget.direct_indexed = 2 * SWAPS_TYPES;
}

/* The types before and after, who has them, and the references of both. */
static void draw(swaps_t *s, rules_rng_t *r)
{
    const uint32_t many = 1 + rules_below(r, SWAPS_IDS);

    for (uint32_t k = 0; k < SWAPS_TYPES; k++) {
        swaps_type_t *was = &s->type[0][k];
        swaps_type_t *to = &s->type[1][k];
        bool lone;

        *was = (swaps_type_t){ 1 + rules_below(r, BRIDGE_SINGLETON),
            rules_below(r, 2) };
        *to = (swaps_type_t){ was->storage, rules_below(r, 2) };
        if (was->storage != BRIDGE_SINGLETON && was->storage != BRIDGE_TOGGLE
            && !rules_below(r, 3))
            to->storage = 1 + rules_below(r, BRIDGE_SINGLETON);
        lone = to->storage == BRIDGE_SINGLETON;
        for (uint32_t e = 0; e < many; e++) {
            s->has[e][k] = (!lone || !s->held[k]) && (rules_below(r, 2)
                || !k);
            s->held[k] += s->has[e][k];
            for (uint32_t i = 0; i < 2; i++)
                s->value[e][k][i] = rules_below(r, 1000);
        }
        s->need[0] += s->held[k] * was->ref;
        s->need[1] += s->held[k] * to->ref;
        s->moves += was->ref != to->ref || was->storage != to->storage;
    }
}

/* A singleton holds no reference that cascades. */
static bool can_cascade(const swaps_t *s, uint32_t k)
{
    return (k % 2 && s->type[0][k].storage != BRIDGE_SINGLETON
        && s->type[1][k].storage != BRIDGE_SINGLETON);
}

static int load(swaps_t *s, bool after)
{
    const char *losses[SWAPS_TYPES];
    plan_module_t m = { .identity = ME, .file = "planned", .guarded = true,
        .reload = after, .losses = losses, .spawns = SWAPS_IDS };
    plan_t p = {};

    for (uint32_t k = 0; k < SWAPS_TYPES; k++) {
        const swaps_type_t *c = &s->type[after][k];

        plan_add(&p, "t 1 %u %u %u %s { uint32_t a; uint32_t b; %s}",
            c->storage, c->ref ? 16 : 8, c->ref ? 8 : 4, NAMES[k],
            !c->ref ? "" : can_cascade(s, k) ? "bridge_ref_cascade_t who; "
            : "bridge_ref_clear_t who; ");
        if (after && s->type[0][k].ref && !c->ref && s->held[k])
            losses[m.loss_count++] = FIELDS[k];
    }
    return (plan_load(&s->w, &p, &m));
}

static bool give(swaps_t *s)
{
    bool ok = !bridge_spawn(s->w.h.w, ME, s->ids, SWAPS_IDS);

    for (uint32_t i = 0; ok && i < SWAPS_IDS * SWAPS_TYPES; i++) {
        const uint32_t k = i % SWAPS_TYPES;
        const uint32_t e = i / SWAPS_TYPES;
        const bridge_edit_t x = { BRIDGE_EDIT_ATTACH, plan_find_type(
            s->w.h.w, NAMES[k]), s->type[0][k].storage == BRIDGE_SINGLETON
            ? 0 : s->ids[e], s->value[e][k] };

        if (s->has[e][k] && s->type[0][k].ref)
            memcpy(s->value[e][k] + 2, &s->ids[(e + k) % SWAPS_IDS], 8);
        ok = !s->has[e][k] || !bridge_write(s->w.h.w, ME, &x, 1);
    }
    return (ok);
}

/* Each entity has its values, in the types of before or of after. */
static bool judge(const swaps_t *s, bool after, rules_try_t *t)
{
    for (uint32_t i = 0; i < SWAPS_IDS * SWAPS_TYPES; i++) {
        const uint32_t k = i % SWAPS_TYPES;
        const uint32_t e = i / SWAPS_TYPES;
        const swaps_type_t *c = &s->type[after][k];
        const bool lone = c->storage == BRIDGE_SINGLETON;
        uint32_t want[4];
        uint32_t got[4] = {};
        int is;

        if (lone && !s->has[e][k])
            continue;
        memcpy(want, s->value[e][k], sizeof(want));
        if (after && !s->type[0][k].ref)
            want[2] = want[3] = 0;
        is = bridge_read_value(s->w.h.w, lone ? 0 : s->ids[e],
            plan_find_type(s->w.h.w, NAMES[k]), (bridge_buffer_t){ got,
            c->ref ? 16 : 8 });
        if (is != s->has[e][k] || (is && memcmp(got, want, c->ref ? 16
            : 8)))
            return (kept_fail(t, "%s the reload, the entity %u has '%s' as "
                "%d with %u %u, and it had %u %u", after ? "after"
                : "before", e, NAMES[k], is, got[0], got[1], want[0],
                want[1]));
    }
    return (true);
}

static bool try_world(swaps_t *s, bool less, uint32_t seen[2], rules_try_t *t)
{
    const bool refused = less && s->need[1] > s->need[0]
        && s->need[1] > 1;
    char want[PLAN_LINE];
    bool ok;
    int got = 0;

    s->budget = s->need[1] > s->need[0] ? s->need[1] - refused : s->need[0];
    s->budget += !s->budget;
    s->w = (plan_world_t){ .wide = true, .roomy = true, .set = set_budget,
        .ud = s };
    (void)snprintf(want, sizeof(want), "what it keeps another way, %u of "
        "its components, could not be moved", s->moves);
    ok = (!plan_open(&s->w) && !load(s, false) && give(s)) || kept_fail(t,
        "no world: %s", plan_heard.error);
    ok = ok && judge(s, false, t);
    plan_forget();
    if (ok)
        got = load(s, true);
    if (ok && (!got == refused || (got && !plan_said(want))))
        ok = kept_fail(t, "%u references become %u with a budget of %u, and "
            "the reload gives %d: %s", s->need[0], s->need[1], s->budget,
            got, plan_heard.error);
    seen[0] += refused;
    seen[1] += !refused && s->need[1] == s->budget && s->need[0];
    ok = ok && judge(s, !got, t) && !bridge_run_phase(s->w.h.w, "update");
    plan_close(&s->w);
    return (ok);
}

/*
** A group of 2 modules gives a type of one of them another field, and the
** other one declares that type for the first time. The group is taken in
** each order, and the value stays: docs/extern/bridge.h.md, *bridge_reload*.
** With twice, the last module also states the type as it was before, and that
** is refused. With nested, both have a type with a field of that type too.
*/
static bool try_group(bool turned, bool twice, bool nested, rules_try_t *t)
{
    static const char *const GRANTS[2] = { "pb:T", "pb:H" };
    static const uint32_t SEVEN = 7;
    static const char *const TEXT[2] = { "t 1 1 4 4 pb:T { uint32_t a; }",
        "t 1 1 8 4 pb:T { uint32_t a; uint32_t b; }" };
    static plan_stated_t made[2];
    plan_world_t w = {};
    bridge_artifact_t a[2];
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &SEVEN };
    uint32_t now[2] = {};
    bool ok = !plan_open(&w);

    for (uint32_t i = 0; ok && i < 4; i++) {
        const uint32_t which = i / 2 ? i % 2 ^ turned : 1 - i % 2;
        const plan_module_t m = { .identity = which ? "pb:two@0.1.0" : ME,
            .file = which ? "planned-two" : "planned", .grants = GRANTS,
            .grant_count = 2 - 2 * which, .guarded = true, .reload = i / 2 };
        static plan_t p[2];

        p[which] = (plan_t){};
        if (which || i / 2)
            plan_add(&p[which], "%s", TEXT[i / 2]);
        if (nested)
            plan_add(&p[which], "t 1 1 %u 4 pb:H { T v; }", i / 2 ? 8 : 4);
        if (twice && i == 3)
            plan_add(&p[which], "%s", TEXT[0]);
        if (i < 2)
            ok = !plan_load(&w, &p[which], &m);
        else {
            plan_state(&made[i - 2], &w, &p[which], &m);
            a[i - 2] = made[i - 2].a;
        }
        if (i == 1) {
            e.type = plan_find_type(w.h.w, "pb:T");
            ok = ok && !bridge_spawn(w.h.w, ME, &e.id, 1)
                && !bridge_write(w.h.w, "pb:two@0.1.0", &e, 1);
        }
    }
    ok = (ok && !bridge_reload(w.h.w, a, 2) == !twice) || kept_fail(t, "a "
        "group with a new declarer %s%s%s: %s", turned ? "last" : "first",
        twice ? " that states 2 layouts" : "", nested ? ", and a type with "
        "it" : "", plan_heard.error);
    (void)bridge_read_value(w.h.w, e.id, plan_find_type(w.h.w, "pb:T"),
        (bridge_buffer_t){ now, twice ? 4 : 8 });
    ok = ok && ((now[0] == SEVEN && !now[1]) || kept_fail(t, "after the "
        "group, the value is %u and %u", now[0], now[1]));
    plan_close(&w);
    return (ok);
}

bool rules_swaps(rules_try_t *t)
{
    static swaps_t s;
    static uint32_t seen[2];
    rules_rng_t r = { t->seed ^ 0x510e527fade682d1ull };
    bool ok = true;

    for (uint32_t i = 0; ok && i < SWAPS_WORLDS; i++) {
        s = (swaps_t){};
        draw(&s, &r);
        ok = try_world(&s, i % 4 == 0, seen, t);
    }
    for (uint32_t i = 0; ok && i < 6; i++)
        ok = try_group(i % 2 != 0, i / 2 == 1, i > 3, t);
    rules_need("a reload with too few references", seen[0]);
    rules_need("a reload that uses each reference", seen[1]);
    return (ok);
}
