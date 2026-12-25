/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_schedule.h"

/* The rows that system i walks: each entity that carries each And type. */
static uint32_t count_rows(match_world_t *s, uint32_t i)
{
    uint32_t rows = 0;
    uint8_t c;

    for (uint32_t e = 0; e < MATCH_ENTITIES; e++) {
        c = s->carry[e];
        rows += (c & s->and_mask[i]) == s->and_mask[i] && !(c
            & s->not_mask[i]);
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
    return (!t->why[0]);
}

/*
** A system walks each entity that carries each type of its And terms and
** none of its Not terms: docs/extern/bridge_abi.h.md, bridge_term_t. Each
** seed counts the entities that an And term kept out, and claims some.
*/
bool rules_match(rules_try_t *t)
{
    static plan_world_t w;
    static match_world_t s;
    rules_rng_t r = { t->seed ^ 0x94d049bb133111ebull };
    plan_t p = {};
    bool ok;

    s = (match_world_t){};
    w = (plan_world_t){};
    schedule_add_types(&p, "pa", MATCH_TYPES);
    match_plan(&s, &p, &r);
    ok = schedule_open(&w, &p, t) && match_carry(&w, &s, &r);
    plan_forget();
    ok = ok && !bridge_run_phase(w.h.w, "update") && judge(&s, t);
    plan_close(&w);
    printf("match: seed %llu: entities that an And term kept out %u\n",
        (unsigned long long)t->seed, s.excluded);
    if (ok && !s.excluded)
        snprintf(t->why, sizeof(t->why), "no And term kept an entity out");
    return (ok && s.excluded && rules_match_aim(&r, t));
}
