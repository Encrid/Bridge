/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_schedule.h"

constexpr uint32_t MATCH_MOST = 64;
constexpr uint64_t MATCH_IDS = 1024;

/* An entity has 1 type or more of each group of Or. */
static bool is_grouped(const match_world_t *s, uint32_t i, uint8_t c)
{
    const uint8_t *g = s->or_mask[i];

    return ((!g[0] || c & g[0]) && (!g[1] || c & g[1]));
}

/* The rows that system i walks: each entity that carries each And type. */
static uint32_t count_rows(match_world_t *s, uint32_t i)
{
    uint32_t rows = 0;
    uint8_t c;

    for (uint32_t e = 0; e < MATCH_ENTITIES; e++) {
        c = s->carry[e];
        rows += (c & s->and_mask[i]) == s->and_mask[i] && !(c
            & s->not_mask[i]) && is_grouped(s, i, c);
        s->excluded += (c & s->and_mask[i]) && (c & s->and_mask[i])
            != s->and_mask[i] && !(c & s->not_mask[i]);
    }
    return (rows);
}

static const plan_record_t *find_ran(const char *name)
{
    const plan_record_t *k = nullptr;

    for (uint32_t j = 0; j < plan_heard.count && j < PLAN_HEARD; j++)
        if (!strcmp(plan_heard.r[j].text, "ran") && strstr(
            plan_heard.r[j].system, name))
            k = &plan_heard.r[j];
    return (k);
}

/*
** A system that reads types of sparse sets walks the set of least rows, of
** those of its And terms.
*/
static bool judge_lead(const match_world_t *s, rules_try_t *t)
{
    const uint32_t first = match_count(s, MATCH_TYPES);
    const uint32_t last = match_count(s, MATCH_TYPES + 2);
    const uint32_t want = first && last ? first < last ? first : last : 0;
    const char name[3] = { 's', 'a' + MATCH_SYSTEMS };
    const plan_record_t *k = find_ran(name);

    return ((k && k->arg[0] == want) || kept_fail(t, "a system of 3 sparse "
        "sets walked %d rows, and the rule walks %u", k ? (int)k->arg[0] : -1,
        want));
}

/* The first generation of an entity is 1, so an id of generation 0 is dead. */
static bool judge_dead(bridge_world_t *w, rules_try_t *t)
{
    for (uint64_t id = 1; id < MATCH_IDS; id++)
        if (bridge_read_value(w, id, 0, (bridge_buffer_t){})
            != BRIDGE_READ_DEAD)
            return (kept_fail(t, "the id %llu, which no spawn gave, is alive",
                (unsigned long long)id));
    return (true);
}

static bool judge(match_world_t *s, rules_try_t *t)
{
    char name[3] = "sa";
    uint32_t want;
    const plan_record_t *k;

    for (uint32_t i = 0; i < MATCH_SYSTEMS && !t->why[0]; i++) {
        name[1] = (char)('a' + i);
        want = count_rows(s, i);
        k = find_ran(name);
        if (!k || k->arg[0] != want)
            snprintf(t->why, sizeof(t->why), "system %s walked %d rows, and "
                "the rule walks %u", name, k ? (int)k->arg[0] : -1, want);
    }
    return (!t->why[0] && judge_lead(s, t));
}

/*
** The host asks for a type in 1 term, or in as many as [budget] terms: the
** answer is the same. With 1 term more, it is refused.
*/
static bool judge_most(const plan_world_t *w, rules_try_t *t)
{
    const uint32_t most = w->h.cfg.budget.terms;
    bridge_system_term_t terms[MATCH_MOST + 1];
    int n[3] = {};

    for (uint32_t i = 0; i <= MATCH_MOST; i++)
        terms[i] = (bridge_system_term_t){ .type = plan_find_type(w->h.w,
            "pa:T0"), .access = BRIDGE_READ, .oper = BRIDGE_AND };
    for (uint32_t i = 0; most <= MATCH_MOST && i < 3; i++)
        n[i] = bridge_match(w->h.w, &(bridge_match_t){ terms, i ? most + i - 1
            : 1, 0 }, nullptr, 0);
    if (most > MATCH_MOST || n[0] < 0 || n[1] != n[0] || n[2] != -1)
        snprintf(t->why, sizeof(t->why), "with [budget] terms of %u, a match "
            "gives %d in 1 term, %d in %u and %d in 1 more", most, n[0], n[1],
            most, n[2]);
    return (!t->why[0]);
}

/*
** A system walks each entity that carries each type of its And terms, none of
** its Not terms, and 1 of each group of Or: docs/extern/bridge_abi.h.md,
** bridge_term_t. Each seed counts the entities that an And term kept out, and
** claims some.
*/
bool rules_match(rules_try_t *t)
{
    static plan_world_t w;
    static match_world_t s;
    rules_rng_t r = { t->seed ^ 0x94d049bb133111ebull };
    plan_t p = {};
    bool ok;

    s = (match_world_t){};
    w = (plan_world_t){ .wide = true };
    schedule_add_types(&p, "pa", MATCH_TYPES);
    match_plan(&s, &p, &r);
    ok = schedule_open(&w, &p, t) && match_carry(&w, &s, &r);
    plan_forget();
    ok = ok && !bridge_run_phase(w.h.w, "update") && judge(&s, t)
        && judge_most(&w, t) && judge_dead(w.h.w, t);
    plan_close(&w);
    printf("match: seed %llu: entities that an And term kept out %u\n",
        (unsigned long long)t->seed, s.excluded);
    if (ok && !s.excluded)
        snprintf(t->why, sizeof(t->why), "no And term kept an entity out");
    return (ok && s.excluded && rules_match_aim(&r, t));
}
