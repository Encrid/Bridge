/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

constexpr uint32_t TWIN = 2;
constexpr uint32_t TWIN_IDS = 6;
constexpr uint32_t TWIN_TYPES = 7;
constexpr uint32_t TWIN_SYSTEMS = 4;
constexpr uint32_t TWIN_BEFORE = 24;
constexpr uint32_t TWIN_STEPS = 5;
constexpr uint32_t TWIN_BIT = 6;

/*
** 2 worlds take the same steps, and 1 of them refuses a reload in between. Its
** systems then see each value that those of the other world see, with no barrier
** between, and after each of the next ones: *bridge_reload* of
** docs/extern/bridge.h.md. The tables go and come back before the reload, so
** their numbers are not in the order in which they were made.
*/
typedef struct {
    plan_world_t w;
    rules_rng_t r;
    uint32_t count;
    uint32_t bad;
    uint32_t split;
    uint32_t keep;
    uint32_t shape[TWIN][TWIN_SYSTEMS];
    bool idle[TWIN][TWIN_SYSTEMS];
    uint64_t ids[TWIN][TWIN_IDS];
    uint8_t has[TWIN][TWIN_IDS];
} twin_t;

/* The records of each step, and the image after it. */
typedef struct {
    uint64_t said[TWIN_STEPS];
    rules_bytes_t image[TWIN_STEPS];
    uint64_t rows;
} twin_seen_t;

/* The storage of each type. The type that names an entity is 5. */
static const enum bridge_storage KEPT[TWIN_TYPES] = { BRIDGE_TABLE,
    BRIDGE_TABLE, BRIDGE_TABLE, BRIDGE_SPARSE_SET, BRIDGE_SPARSE_SET,
    BRIDGE_TABLE, BRIDGE_TOGGLE };

/*
** The terms of a system: 1 table or more, a toggle, a lead of 2 sparse sets or
** of 1, the ids of a target, and a type that changed. The first ones can be
** split.
*/
static const struct {
    uint32_t type[2];
    enum bridge_oper oper[2];
} SHAPES[] = { { { 0, 1 }, { BRIDGE_AND, BRIDGE_NOT } },
    { { 1, 0 }, { BRIDGE_AND, BRIDGE_OPTIONAL } },
    { { 6, 2 }, { BRIDGE_AND, BRIDGE_OPTIONAL } },
    { { 0, 3 }, { BRIDGE_AND, BRIDGE_AND } },
    { { 3, 4 }, { BRIDGE_AND, BRIDGE_AND } },
    { { 4, 2 }, { BRIDGE_AND, BRIDGE_NOT } },
    { { 5, 0 }, { BRIDGE_AND, BRIDGE_TARGET_AND } },
    { { 2, 1 }, { BRIDGE_CHANGED, BRIDGE_OPTIONAL } } };

constexpr uint32_t TWIN_SHAPES = sizeof(SHAPES) / sizeof(*SHAPES);
constexpr uint32_t TWIN_SPLITS = 3;

static void set_keep(host_t *h, void *ud)
{
    const twin_t *s = ud;

    h->cfg.table_keep = s->keep;
    h->cfg.track_changes = BRIDGE_TRUE;
}

static void make_plan(plan_t *p, const twin_t *s, uint32_t i, bool next)
{
    const char x = (char)('a' + i);

    *p = (plan_t){};
    for (uint32_t k = 0; k < TWIN_TYPES; k++)
        plan_add(p, "t 1 %u %u %u p%c:T%u { %s v; }", (uint32_t)KEPT[k],
            k == 5 ? 8 : 4, k == 5 ? 8 : 4, x, k, k == 5
            ? "bridge_ref_clear_t" : "uint32_t");
    plan_add(p, "l 8");
    for (uint32_t k = 0; k < TWIN_SYSTEMS; k++) {
        const uint32_t n = s->shape[i][k];
        char terms[40];

        (void)snprintf(terms, sizeof(terms), "%u.1.%u,%u.1.%u",
            SHAPES[n].type[0], (uint32_t)SHAPES[n].oper[0],
            SHAPES[n].type[1], (uint32_t)SHAPES[n].oper[1]);
        plan_add(p, "n %u", s->idle[i][k]);
        if (s->split > 1 && n < TWIN_SPLITS)
            plan_add(p, "k update %u %s - -", (uint32_t)BRIDGE_RUN_SPLIT,
                terms);
        else
            plan_add(p, "s update %s - -", terms);
    }
    plan_add(p, "o %u 0.1.1 - - -", (uint32_t)(BRIDGE_ON_ENTER
        | BRIDGE_ON_LEAVE));
    if (next && i == s->bad)
        plan_add(p, "t 1 1 8 8 p%c:T0 { uint64_t v; }", x);
}

static plan_module_t get_module(const twin_t *s, uint32_t i, bool next)
{
    plan_module_t m = plan_pair(i, next);

    m.spawns = 4 * TWIN_IDS;
    m.split = (uint8_t)s->split;
    return (m);
}

static bool load(twin_t *s)
{
    plan_t p;
    bool ok = !plan_open(&s->w);

    for (uint32_t i = 0; ok && i < s->count; i++) {
        const plan_module_t m = get_module(s, i, false);

        make_plan(&p, s, i, false);
        ok = !plan_load(&s->w, &p, &m) && !bridge_spawn(s->w.h.w, plan_who[i],
            s->ids[i], TWIN_IDS);
    }
    return (ok);
}

static int reload(twin_t *s)
{
    plan_module_t m[TWIN];
    plan_t p[TWIN];

    for (uint32_t i = 0; i < s->count; i++) {
        m[i] = get_module(s, i, true);
        make_plan(&p[i], s, i, true);
    }
    return (plan_reload(&s->w, p, m, s->count));
}

/*
** The new instance states its systems, and then a type 2 ways. So the reload is
** refused after the systems of the old ones stood aside, and for that only.
*/
static bool try_reload(twin_t *s, rules_try_t *t)
{
    char why[64];

    (void)snprintf(why, sizeof(why), "type 'p%c:T0' has another component "
        "layout here", 'a' + (int)s->bad);
    plan_forget();
    if (!reload(s))
        return (kept_fail(t, "the reload of a type that is stated 2 ways "
            "works"));
    return (plan_said(why) || kept_fail(t, "the reload is not refused for a "
        "type that is stated 2 ways: %s", plan_heard.error));
}

/*
** 1 entity gets a type, loses it, turns its toggle, or goes and a new one
** comes. So a table fills, empties, or grows.
*/
static bool edit(twin_t *s)
{
    const uint32_t i = rules_below(&s->r, s->count);
    const uint32_t e = rules_below(&s->r, TWIN_IDS);
    const uint32_t k = rules_below(&s->r, TWIN_TYPES);
    const uint32_t how = rules_below(&s->r, 8);
    const bool held = s->has[i][e] >> k & 1;
    const bool ends = !how;
    char name[] = "pa:T0";
    uint64_t v = k == 5 ? s->ids[i][rules_below(&s->r, TWIN_IDS)]
        : rules_below(&s->r, 1000);
    bridge_edit_t x = { .id = s->ids[i][e], .value = &v };

    name[1] = (char)('a' + i);
    name[4] = (char)('0' + k);
    x.type = ends ? 0 : plan_find_type(s->w.h.w, name);
    x.kind = ends ? BRIDGE_EDIT_DESTROY : !held || how < 4
        ? BRIDGE_EDIT_ATTACH : k == TWIN_BIT ? BRIDGE_EDIT_TOGGLE
        : BRIDGE_EDIT_DETACH;
    if (x.kind == BRIDGE_EDIT_TOGGLE)
        v &= 1;
    if (x.kind == BRIDGE_EDIT_ATTACH)
        s->has[i][e] |= (uint8_t)(1u << k);
    if (x.kind == BRIDGE_EDIT_DETACH)
        s->has[i][e] &= (uint8_t)~(1u << k);
    if (ends)
        s->has[i][e] = 0;
    return (!bridge_write(s->w.h.w, plan_who[i], &x, 1) && (!ends
        || !bridge_spawn(s->w.h.w, plan_who[i], &s->ids[i][e], 1)));
}

/* A digest of the records of a step, in their order. */
static uint64_t read_said(uint64_t *rows)
{
    uint64_t h = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        plan_record_t *k = &plan_heard.r[i];
        void *const at[4] = { k->text, k->system, k->identity, k->arg };
        const size_t len[4] = { strlen(k->text), strlen(k->system),
            strlen(k->identity), sizeof(k->arg) };

        for (uint32_t n = 0; n < 4; n++)
            h = h * 31 + rules_hash((rules_bytes_t){ at[n], (int64_t)len[n] });
        *rows += !strcmp(k->text, "ran") ? k->arg[0] : 0;
    }
    return (h);
}

/*
** The steps after the reload. The first phase runs with no barrier between, or
** after the barrier of an edit.
*/
static bool follow(twin_t *s, twin_seen_t *seen)
{
    bool ok = true;

    for (uint32_t i = 0; ok && i < TWIN_STEPS; i++) {
        const uint32_t edits = i ? 1 + rules_below(&s->r, 3)
            : rules_below(&s->r, 2);

        plan_forget();
        for (uint32_t n = 0; ok && n < edits; n++)
            ok = edit(s);
        ok = ok && !bridge_run_phase(s->w.h.w, "update");
        seen->said[i] = read_said(&seen->rows);
        if (ok)
            seen->image[i] = rules_take(s->w.h.w, -1);
        ok = ok && plan_heard.count < PLAN_HEARD;
    }
    return (ok);
}

static bool live(const twin_t *drawn, bool refuses, twin_seen_t *seen,
    rules_try_t *t)
{
    static twin_t s;
    bool ok;

    s = *drawn;
    s.w.ud = &s;
    ok = load(&s);
    for (uint32_t i = 0; ok && i < TWIN_BEFORE; i++)
        ok = edit(&s) && (i % 4 || !bridge_run_phase(s.w.h.w, "update"));
    ok = ok || kept_fail(t, "no world: %s", plan_heard.error);
    ok = ok && (!refuses || try_reload(&s, t));
    ok = ok && (follow(&s, seen) || kept_fail(t, "no step after the reload: "
        "%s", plan_heard.error));
    plan_close(&s.w);
    return (ok);
}

static void draw(twin_t *s, rules_rng_t *r)
{
    *s = (twin_t){ .w = { .wide = true, .roomy = true, .set = set_keep },
        .count = 1 + rules_below(r, TWIN), .split = 1 + rules_below(r, 3),
        .keep = 1 + rules_below(r, 3) };
    s->bad = rules_below(r, s->count);
    for (uint32_t i = 0; i < TWIN * TWIN_SYSTEMS; i++) {
        s->shape[i / TWIN_SYSTEMS][i % TWIN_SYSTEMS] = rules_below(r,
            TWIN_SHAPES);
        s->idle[i / TWIN_SYSTEMS][i % TWIN_SYSTEMS] = rules_below(r, 2);
    }
    s->r = (rules_rng_t){ rules_below(r, UINT32_MAX) };
}

bool rules_kept_twin(rules_rng_t *r, rules_try_t *t)
{
    static twin_t drawn;
    twin_seen_t seen[2] = {};
    char what[64];
    bool ok;

    draw(&drawn, r);
    ok = live(&drawn, false, &seen[0], t) && live(&drawn, true, &seen[1], t);
    for (uint32_t i = 0; ok && i < TWIN_STEPS; i++) {
        (void)snprintf(what, sizeof(what), "phase %u after a refused reload "
            "of %u", i + 1, drawn.count);
        ok = (seen[0].said[i] == seen[1].said[i] || kept_fail(t, "in %s, a "
            "system sees another value than with no reload", what))
            && rules_same(seen[0].image[i], seen[1].image[i], t, what);
    }
    for (uint32_t i = 0; i < 2 * TWIN_STEPS; i++)
        free(seen[i / TWIN_STEPS].image[i % TWIN_STEPS].at);
    rules_need("a row that a system sees after a refused reload",
        seen[1].rows);
    return (ok);
}
