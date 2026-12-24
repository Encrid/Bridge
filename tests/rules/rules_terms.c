/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_terms.h"

constexpr uint32_t TERMS_TRIES = 48;
constexpr char TERMS_ME[] = "pa:one@0.1.0";

/* Mostly a term that is good alone: 1 of 12 has a number at a limit. */
static void draw_term(terms_t *x, rules_rng_t *r, uint32_t i)
{
    static const uint32_t SPOILT[4][3] = { { TERMS_TYPES, UINT32_MAX,
        TERMS_TYPES + 1 }, { 0, 3, 255 }, { 0, 8, 255 }, { 1, 2, 65535 } };
    terms_term_t *t = &x->term[i];
    uint32_t *const each[4] = { &t->slot, &t->access, &t->oper, &t->field };
    const uint32_t which = rules_below(r, 4);

    t->slot = x->events == BRIDGE_ON_MESSAGE && rules_below(r, 6) ? 8
        : rules_below(r, TERMS_TYPES);
    t->access = 1 + (!rules_below(r, 4) && !TERMS_TYPE[t->slot].refs);
    t->oper = rules_below(r, 3) ? BRIDGE_AND + rules_below(r, 3)
        : 1 + rules_below(r, 7);
    t->field = 0;
    if (i && TERMS_TYPE[x->term[i - 1].slot % TERMS_TYPES].refs
        && rules_below(r, 2)) {
        t->oper = rules_below(r, 2) ? BRIDGE_TARGET_AND : BRIDGE_TARGET_NOT;
        t->field = rules_below(r, 3);
    }
    if (i && x->term[i - 1].oper == BRIDGE_OR && rules_below(r, 4))
        t->oper = BRIDGE_OR;
    if (!rules_below(r, 12))
        *each[which] = SPOILT[which][rules_below(r, 3)];
}

static void draw(terms_t *x, rules_rng_t *r)
{
    const uint32_t kind = rules_below(r, 8);

    x->events = kind < 5 ? 0 : kind == 5 ? BRIDGE_ON_MESSAGE
        : 1 + rules_below(r, 7);
    if (x->events && !rules_below(r, 16))
        x->events += 8u << rules_below(r, 2);
    x->idle = rules_below(r, 24) ? 1 + rules_below(r, 2)
        : 3 * rules_below(r, 2);
    x->run = rules_below(r, 24) ? 1 + rules_below(r, 4)
        : 5 * rules_below(r, 2);
    x->count = x->events == BRIDGE_ON_MESSAGE ? 1 : rules_below(r, 4);
    if (!rules_below(r, 16))
        x->count = TERMS_MOST + rules_below(r, 2);
    for (uint32_t i = 0; i < x->count; i++)
        draw_term(x, r, i);
}

static void write_plan(const terms_t *x, plan_t *p)
{
    char list[256] = "-";
    int at = 0;

    p->count = 0;
    for (uint32_t k = 0; k < TERMS_TYPES; k++)
        plan_add(p, "t %u %u %u %u pa:K%u %s", TERMS_TYPE[k].size
            ? BRIDGE_STRUCT : BRIDGE_TAG, (uint32_t)TERMS_TYPE[k].storage,
            TERMS_TYPE[k].size, TERMS_TYPE[k].align, k, TERMS_TYPE[k].desc);
    for (uint32_t i = 0; i < x->count; i++)
        at += snprintf(list + at, sizeof(list) - (size_t)at,
            "%s%u.%u.%u.%u", i ? "," : "", x->term[i].slot,
            x->term[i].access, x->term[i].oper, x->term[i].field);
    plan_add(p, "q %u %u %u %u %s", x->events, x->idle, x->run, x->count,
        list);
}

/* The world lists the statement as the module gave it. */
static bool judge_listed(const plan_world_t *w, const terms_t *x,
    rules_try_t *t)
{
    bridge_system_term_t terms[TERMS_MOST] = {};
    bridge_system_row_t row = {};
    char name[16];

    if (bridge_list_systems(w->h.w, &row, 1) != 1 || strcmp(row.name,
        x->events ? "oa" : "sa") || strcmp(row.identity, TERMS_ME)
        || (x->events ? row.phase != nullptr : strcmp(row.phase, "update"))
        || row.events != x->events || row.terms != x->count
        || bridge_system_terms(w->h.w, 0, terms, TERMS_MOST)
        != (int)x->count)
        return (kept_fail(t, "the list has '%s' with the events %u and %u "
            "terms", row.name, row.events, row.terms));
    for (uint32_t i = 0; i < x->count; i++) {
        const terms_term_t *s = &x->term[i];
        const bool not = s->oper == BRIDGE_NOT
            || s->oper == BRIDGE_TARGET_NOT;

        snprintf(name, sizeof(name), "pa:K%u", s->slot);
        if (terms[i].type != plan_find_type(w->h.w, name)
            || terms[i].access != (not ? BRIDGE_READ : s->access)
            || terms[i].oper != s->oper)
            return (kept_fail(t, "the list has the term %u as %u.%u.%u", i,
                terms[i].type, (uint32_t)terms[i].access,
                (uint32_t)terms[i].oper));
    }
    return (true);
}

static bool try_one(plan_world_t *w, terms_t *x, rules_try_t *t)
{
    const plan_module_t m = { .identity = TERMS_ME, .file = "planned" };
    plan_t p;
    bool said = false;
    bool ok;
    int refused;

    write_plan(x, &p);
    terms_judge(x);
    plan_forget();
    refused = plan_load(w, &p, &m);
    for (uint32_t i = 0; i < x->fault_count && i < TERMS_FAULTS; i++)
        said = said || plan_said(x->fault[i]);
    ok = x->fault_count ? refused && said : !refused;
    if (!ok)
        return (kept_fail(t, "\"%s\" %s: %s; and the model has %u faults: "
            "%s", p.lines[TERMS_TYPES], refused ? "is refused" : "loads",
            plan_heard.error, x->fault_count, x->fault_count ? x->fault[0]
            : ""));
    if (refused)
        return (true);
    ok = judge_listed(w, x, t) && (!bridge_run_phase(w->h.w, "update")
        || kept_fail(t, "no run: %s", plan_heard.error));
    (void)bridge_unload(w->h.w, TERMS_ME);
    return (ok);
}

bool rules_terms(rules_try_t *t)
{
    static terms_t x;
    rules_rng_t r = { t->seed ^ 0xcbbb9d5dc1059ed8ull };
    plan_world_t w = { .wide = true, .untracked = rules_below(&r, 4) == 0 };
    uint32_t took = 0;
    bool ok = !plan_open(&w) || kept_fail(t, "no world: %s",
        plan_heard.error);

    for (uint32_t i = 0; ok && i < TERMS_TRIES; i++) {
        x = (terms_t){ .tracked = !w.untracked };
        draw(&x, &r);
        ok = try_one(&w, &x, t);
        took += !x.fault_count;
    }
    plan_close(&w);
    printf("terms: seed %llu: %u taken of %u\n",
        (unsigned long long)t->seed, took, TERMS_TRIES);
    return (ok);
}
