/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_schedule.h"

/*
** A system with a target term gets the ids that pass each term. The entity
** that a reference names must carry the type, or must not, or there is none:
** docs/extern/bridge_abi.h.md, *Target terms*. No term tests a toggle bit.
*/
constexpr uint32_t AIM_TYPES = 7;
constexpr uint32_t AIM_TO = AIM_TYPES;
constexpr uint32_t AIM_WALKED = 5;
constexpr uint32_t AIM_SYSTEMS = 4;
constexpr uint32_t AIM_IDS = 10;
constexpr uint32_t AIM_ROUNDS = 6;
constexpr uint32_t AIM_EDITS = 24;
constexpr uint32_t AIM_TERMS = 6;

static const char ME[] = "pa:one@0.1.0";
static const char *const NAMES[AIM_TYPES + 1] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3", "pa:T4", "pa:T5", "pa:T6", "pa:To" };
static const enum bridge_storage STORED[AIM_TYPES] = { BRIDGE_TABLE,
    BRIDGE_TABLE, BRIDGE_TOGGLE, BRIDGE_SPARSE_SET, BRIDGE_SPARSE_SET,
    BRIDGE_DIRECT_INDEXED, BRIDGE_SINGLETON };

typedef struct {
    uint32_t type;
    uint32_t oper;
    uint32_t field;
} aim_term_t;

/* The place 0 is no entity, so a reference to it is 0. */
typedef struct {
    plan_world_t w;
    aim_term_t term[AIM_SYSTEMS][AIM_TERMS];
    uint32_t terms[AIM_SYSTEMS];
    uint64_t ids[AIM_IDS + 1];
    bool has[AIM_IDS + 1][AIM_TYPES + 1];
    uint32_t to[AIM_IDS + 1][2];
    bool skips;
    bool lone;
    bool sparse_to;
} aim_t;

static uint32_t reached[4];

static bool fail(rules_try_t *t, const char *what, uint32_t i, uint32_t want)
{
    snprintf(t->why, sizeof(t->why), "%s in system s%c, and the model has "
        "%u: %.300s", what, (char)('a' + i), want, plan_heard.error);
    return (false);
}

/*
** Walked terms, the reference, and 1 to 3 terms of what it names. An optional
** term keeps no entity out, in whichever storage layout its type is. The first
** system leaves out the entities of a table.
*/
static void draw_terms(aim_t *s, uint32_t i, rules_rng_t *r)
{
    static const uint32_t OPERS[4] = { BRIDGE_AND, BRIDGE_AND, BRIDGE_NOT,
        BRIDGE_OPTIONAL };
    const uint32_t first = i ? rules_below(r, AIM_WALKED) : 0;
    const uint32_t walked = i ? rules_below(r, 3) : 1;
    const uint32_t aimed = 1 + rules_below(r, 3);
    const uint32_t shift = rules_below(r, 2 * AIM_TYPES);
    aim_term_t *at = s->term[i];

    for (uint32_t k = 0; k < walked; k++)
        *at++ = (aim_term_t){ (first + k) % AIM_WALKED,
            i ? OPERS[rules_below(r, 4)] : BRIDGE_NOT, 0 };
    *at++ = (aim_term_t){ AIM_TO, BRIDGE_AND, 0 };
    for (uint32_t k = 0; k < aimed; k++) {
        const uint32_t both = (shift + 5 * k) % (2 * AIM_TYPES);

        *at++ = (aim_term_t){ both / 2, rules_below(r, 2)
            ? BRIDGE_TARGET_AND : BRIDGE_TARGET_NOT, both % 2 };
    }
    s->terms[i] = (uint32_t)(at - s->term[i]);
}

static bool open_world(aim_t *s, rules_rng_t *r, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    plan_t p = {};

    *s = (aim_t){ .w = { .wide = true }, .skips = rules_below(r, 2),
        .sparse_to = rules_below(r, 2) };
    for (uint32_t k = 0; k < AIM_TYPES; k++)
        plan_add(&p, "t 1 %u 4 4 %s { uint32_t v; }", STORED[k], NAMES[k]);
    plan_add(&p, "t 1 %u 16 8 pa:To { bridge_ref_clear_t a; "
        "bridge_ref_clear_t b; }", s->sparse_to ? BRIDGE_SPARSE_SET
        : rules_below(r, 2) ? BRIDGE_TABLE : BRIDGE_TOGGLE);
    plan_add(&p, "n %u", s->skips);
    for (uint32_t i = 0; i < AIM_SYSTEMS; i++) {
        char text[96];
        int at = 0;

        draw_terms(s, i, r);
        for (uint32_t k = 0; k < s->terms[i]; k++)
            at += snprintf(text + at, sizeof(text) - (size_t)at,
                "%s%u.1.%u", k ? "," : "", s->term[i][k].type,
                s->term[i][k].oper + 16 * s->term[i][k].field);
        plan_add(&p, "s update %s - -", text);
    }
    if (plan_open(&s->w) || plan_load(&s->w, &p, &m) || bridge_spawn(
        s->w.h.w, ME, s->ids + 1, AIM_IDS))
        return (fail(t, "no world", 0, 0));
    return (true);
}

/* The host destroys an entity, and a new one has its place. */
static bool renew(aim_t *s, uint32_t e)
{
    const bridge_edit_t x = { BRIDGE_EDIT_DESTROY, 0, s->ids[e], nullptr };

    memset(s->has[e], 0, sizeof(s->has[e]));
    for (uint32_t i = 1; i <= AIM_IDS; i++)
        for (uint32_t f = 0; f < 2; f++)
            if (s->to[i][f] == e)
                s->to[i][f] = 0;
    return (!bridge_write(s->w.h.w, ME, &x, 1)
        && !bridge_spawn(s->w.h.w, ME, &s->ids[e], 1));
}

/* The singleton is the last type, and no edit of the first round sets it. */
static bool edit(aim_t *s, uint32_t round, rules_rng_t *r)
{
    const uint32_t e = 1 + rules_below(r, AIM_IDS);
    const uint32_t k = rules_below(r, 2) ? AIM_TO : rules_below(r, AIM_TYPES
        - !round);
    const bool lone = k < AIM_TYPES && STORED[k] == BRIDGE_SINGLETON;
    uint64_t value[2] = {};
    bridge_edit_t x = { BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
        NAMES[k]), lone ? 0 : s->ids[e], value };

    if (!rules_below(r, 12))
        return (renew(s, e));
    if (s->has[e][k] && !lone && !rules_below(r, 3)) {
        x.kind = BRIDGE_EDIT_DETACH;
        x.value = nullptr;
    } else if (s->has[e][k] && k == 2) {
        x.kind = BRIDGE_EDIT_TOGGLE;
        x.value = nullptr;
    }
    s->has[e][k] = x.kind != BRIDGE_EDIT_DETACH && !lone;
    s->lone |= lone;
    for (uint32_t f = 0; k == AIM_TO && f < 2; f++) {
        s->to[e][f] = rules_below(r, AIM_IDS + 1);
        value[f] = s->ids[s->to[e][f]];
    }
    return (!bridge_write(s->w.h.w, ME, &x, 1));
}

static bool passes(const aim_t *s, uint32_t i, uint32_t e)
{
    for (uint32_t k = 0; k < s->terms[i]; k++) {
        const aim_term_t *x = &s->term[i][k];
        const bool aimed = x->oper >= BRIDGE_TARGET_AND;
        const uint32_t on = aimed ? s->to[e][x->field] : e;

        if (x->oper != BRIDGE_OPTIONAL && s->has[on][x->type] != (x->oper == BRIDGE_AND
            || x->oper == BRIDGE_TARGET_AND))
            return (false);
    }
    return (true);
}

/* A sparse set and a direct-indexed type have cells, and a set singleton. */
static bool judge_kept(const aim_t *s, uint32_t i, rules_try_t *t)
{
    uint32_t want = (uint32_t)s->lone << 6 | (uint32_t)s->sparse_to << AIM_TO;

    for (uint32_t k = 0; k < AIM_TYPES; k++)
        want |= (uint32_t)(STORED[k] == BRIDGE_SPARSE_SET
            || STORED[k] == BRIDGE_DIRECT_INDEXED) << k;
    for (uint32_t j = 0; j < plan_heard.count && j < PLAN_HEARD; j++)
        if (!strcmp(plan_heard.r[j].text, "kept")
            && plan_heard.r[j].arg[0] != want)
            return (fail(t, "other kept types", i, want));
    return (true);
}

static bool judge(const aim_t *s, uint32_t i, rules_try_t *t)
{
    char name[] = "sa";
    const plan_record_t *k = nullptr;
    uint32_t want[2] = {};

    name[1] = (char)('a' + i);
    for (uint32_t e = 1; e <= AIM_IDS; e++)
        if (passes(s, i, e)) {
            want[0]++;
            want[1] += (uint32_t)s->ids[e];
        }
    for (uint32_t j = 0; j < plan_heard.count && j < PLAN_HEARD; j++)
        if (!strcmp(plan_heard.r[j].text, "ran") && strstr(
            plan_heard.r[j].system, name))
            k = &plan_heard.r[j];
    reached[!want[0]]++;
    reached[2] += want[0] > 1;
    reached[3] += !k;
    if (!k != (s->skips && !want[0]))
        return (fail(t, "a run, or none", i, want[0]));
    if (k && (k->arg[0] != want[0] || k->arg[1] != want[1]))
        return (fail(t, "other ids", i, want[0]));
    return (true);
}

bool rules_match_aim(rules_rng_t *r, rules_try_t *t)
{
    static aim_t s;
    bool ok = open_world(&s, r, t);

    for (uint32_t n = 0; ok && n < AIM_ROUNDS; n++) {
        for (uint32_t k = 0; ok && k < AIM_EDITS; k++)
            ok = edit(&s, n, r) || fail(t, "no write", 0, 0);
        plan_forget();
        ok = ok && (!bridge_run_phase(s.w.h.w, "update")
            || fail(t, "no phase", 0, 0));
        ok = ok && judge_kept(&s, 0, t);
        for (uint32_t i = 0; ok && i < AIM_SYSTEMS; i++)
            ok = judge(&s, i, t);
    }
    plan_close(&s.w);
    rules_need("ids that pass a target term", reached[0]);
    rules_need("a target term that no id passes", reached[1]);
    rules_need("more ids than 1 that pass", reached[2]);
    rules_need("a system skipped with no id", reached[3]);
    return (ok);
}
