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
constexpr uint32_t TERMS_RARE = 9;
constexpr uint32_t TERMS_OTHER = 6;

/* The texts of the model: tests/rules/rules_terms_judge.c. */
constexpr uint32_t TERMS_KINDS = 29;

static const char *alone[TERMS_KINDS];
static uint32_t alone_count;

/* A term that is good alone, but it can follow a term that it does not fit. */
static void draw_term(terms_t *x, rules_rng_t *r, uint32_t i)
{
    terms_term_t *t = &x->term[i];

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
}

static void draw(terms_t *x, rules_rng_t *r)
{
    const uint32_t kind = rules_below(r, 8);

    x->events = kind < 5 ? 0 : kind == 5 ? BRIDGE_ON_MESSAGE
        : 1 + rules_below(r, 7);
    x->idle = 1 + rules_below(r, 2);
    x->run = 1 + rules_below(r, 4);
    x->count = x->events == BRIDGE_ON_MESSAGE ? 1 : rules_below(r, 4);
    for (uint32_t i = 0; i < x->count; i++)
        draw_term(x, r, i);
}

/*
** Terms of table types and of sparse sets, where the first that selects leads
** the walk. Only that one can be a sparse set of BRIDGE_CHANGED.
*/
static void draw_sparse(terms_t *x, rules_rng_t *r)
{
    static const uint32_t SLOT[4] = { 0, 3, 4, 5 };
    static const uint32_t OPER[4] = { BRIDGE_AND, BRIDGE_CHANGED,
        BRIDGE_CHANGED, BRIDGE_NOT };

    x->count = 2 + rules_below(r, 2);
    for (uint32_t i = 0; i < x->count; i++)
        x->term[i] = (terms_term_t){ SLOT[rules_below(r, 4)], BRIDGE_READ,
            OPER[rules_below(r, 4)], 0 };
}

/* A statement of terms that chance seldom gives. */
static void draw_rare(terms_t *x, rules_rng_t *r, uint32_t which)
{
    static const terms_term_t RARE[5][3] = {
        { { 0, 1, BRIDGE_AND, 0 }, { 0, 1, BRIDGE_AND, 0 } },
        { { 1, 1, BRIDGE_AND, 0 }, { 0, 1, BRIDGE_TARGET_AND, 1 },
            { 3, 1, BRIDGE_CHANGED, 0 } },
        { { 8, 1, BRIDGE_AND, 0 }, { 8, 1, BRIDGE_AND, 0 } },
        { { 5, 1, BRIDGE_AND, 0 }, { 1, BRIDGE_WRITE, BRIDGE_AND, 0 } },
        { { 4, 1, BRIDGE_AND, 0 }, { 5, 1, BRIDGE_NOT, 0 } }
    };

    x->events = which == 2 ? BRIDGE_ON_MESSAGE : 0;
    if (which >= 5) {
        draw_sparse(x, r);
        return;
    }
    memcpy(x->term, RARE[which], sizeof(RARE[which]));
    x->count = which ? 2 + (which == 1) : TERMS_MOST + rules_below(r, 2);
    for (uint32_t i = 2; !which && i < x->count; i++)
        x->term[i] = x->term[0];
}

/*
** Each second statement has 1 more fault, in turn: a number of a term or of
** the statement at its limit, or terms that do not go together.
*/
static void spoil(terms_t *x, rules_rng_t *r, uint64_t turn)
{
    static const uint32_t TERM[4][4] = { { TERMS_TYPES, UINT32_MAX,
        TERMS_TYPES + 1, TERMS_TYPES }, { 0, BRIDGE_WRITE, 3, 255 },
        { 0, 7, 8, 255 }, { 1, 2, 3, 65535 } };
    static const uint32_t OTHER[TERMS_OTHER] = { 0, 3, 0, 5, 8, 16 };
    const uint32_t which = (uint32_t)(turn % (16 + TERMS_OTHER + TERMS_RARE));
    terms_term_t *t = &x->term[x->count ? rules_below(r, x->count) : 0];
    uint32_t *const each[4] = { &t->slot, &t->access, &t->oper, &t->field };

    if (which < 16)
        *each[which / 4] = TERM[which / 4][which % 4];
    else if (which >= 16 + TERMS_OTHER)
        draw_rare(x, r, which - 16 - TERMS_OTHER);
    else if (which < 20)
        *(which < 18 ? &x->idle : &x->run) = OTHER[which - 16];
    else
        x->events += OTHER[which - 16];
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

/*
** Keeps each text of the model that was the only fault of a statement: then
** Bridge has no other reason to refuse it.
*/
static void note_alone(const terms_t *x)
{
    uint32_t i = 0;

    if (x->fault_count != 1)
        return;
    while (i < alone_count && strcmp(alone[i], x->kind))
        i++;
    if (i == alone_count && i < TERMS_KINDS)
        alone[alone_count++] = x->kind;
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
    note_alone(x);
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
    static uint64_t all;
    rules_rng_t r = { t->seed ^ 0xcbbb9d5dc1059ed8ull };
    plan_world_t w = { .wide = true, .untracked = rules_below(&r, 4) == 0 };
    uint32_t took = 0;
    bool ok = !plan_open(&w) || kept_fail(t, "no world: %s",
        plan_heard.error);

    for (uint32_t i = 0; ok && i < TERMS_TRIES; i++) {
        x = (terms_t){ .tracked = !w.untracked };
        draw(&x, &r);
        if (i % 2)
            spoil(&x, &r, (t->seed * TERMS_TRIES + i) / 2);
        ok = try_one(&w, &x, t);
        took += !x.fault_count;
    }
    plan_close(&w);
    all += took;
    rules_need("each fault of a statement, with no other fault",
        alone_count == TERMS_KINDS);
    rules_need("a statement that is taken", all);
    printf("terms: seed %llu: %u taken of %u\n",
        (unsigned long long)t->seed, took, TERMS_TRIES);
    return (ok);
}
