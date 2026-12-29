/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_schedule.h"

static void write_terms(const match_world_t *s, uint32_t i, char *out,
    size_t room)
{
    uint32_t both = (uint32_t)(s->and_mask[i] | s->not_mask[i]);
    int used = 0;

    for (uint32_t k = 0; k < MATCH_TYPES; k++)
        if (both >> k & 1)
            used += snprintf(out + used, room - (size_t)used, "%s%u.1.%u",
                used ? "," : "", k, s->and_mask[i] >> k & 1 ? BRIDGE_AND
                : BRIDGE_NOT);
}

/* A group of 2 types of Or, a term of And or of Not, and a second group. */
static void plan_groups(match_world_t *s, uint32_t i, plan_t *p,
    rules_rng_t *r)
{
    const uint32_t k = rules_below(r, MATCH_TYPES);
    const bool wants = rules_below(r, 2) != 0;
    uint32_t t[MATCH_TYPES];

    for (uint32_t j = 0; j < MATCH_TYPES; j++)
        t[j] = (k + j) % MATCH_TYPES;
    s->and_mask[i] = (uint8_t)(wants << t[2]);
    s->not_mask[i] = (uint8_t)(!wants << t[2]);
    s->or_mask[i][0] = (uint8_t)(1u << t[0] | 1u << t[1]);
    s->or_mask[i][1] = (uint8_t)(1u << t[3] | 1u << t[4]);
    plan_add(p, "s update %u.1.%u,%u.1.%u,%u.1.%u,%u.1.%u,%u.1.%u - -", t[0],
        BRIDGE_OR, t[1], BRIDGE_OR, t[2], wants ? BRIDGE_AND : BRIDGE_NOT,
        t[3], BRIDGE_OR, t[4], BRIDGE_OR);
}

/*
** Each system but the last has 2 or more terms of And, and 0 or 1 of Not, of
** read. The last has 2 groups of Or. The system after them reads 3 types that
** sparse sets keep: 2 of And, and 1 of Not between them.
*/
void match_plan(match_world_t *s, plan_t *p, rules_rng_t *r)
{
    char terms[64];
    uint32_t k;

    for (uint32_t i = 0; i + 1 < MATCH_SYSTEMS; i++) {
        s->and_mask[i] = 0;
        while (__builtin_popcount(s->and_mask[i]) < 2)
            s->and_mask[i] |= (uint8_t)(1u << rules_below(r, MATCH_TYPES));
        k = rules_below(r, MATCH_TYPES);
        s->not_mask[i] = 0;
        if (!(s->and_mask[i] >> k & 1) && rules_below(r, 2))
            s->not_mask[i] = (uint8_t)(1u << k);
        write_terms(s, i, terms, sizeof(terms));
        plan_add(p, "s update %s - -", terms);
    }
    plan_groups(s, MATCH_SYSTEMS - 1, p, r);
    for (k = 0; k < MATCH_SETS; k++)
        plan_add(p, "t 1 %u 4 4 pa:T%u { uint32_t v; }", BRIDGE_SPARSE_SET,
            MATCH_TYPES + k);
    plan_add(p, "s update %u.1.%u,%u.1.%u,%u.1.%u - -", MATCH_TYPES, BRIDGE_AND,
        MATCH_TYPES + 1, BRIDGE_NOT, MATCH_TYPES + 2, BRIDGE_AND);
}

static uint32_t gather(const match_world_t *s, uint32_t k, uint64_t *ids)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < MATCH_ENTITIES; i++)
        if (s->carry[i] >> k & 1)
            ids[n++] = s->ids[i];
    return (n);
}

/* How many entities have the type k. */
uint32_t match_count(const match_world_t *s, uint32_t k)
{
    uint64_t ids[MATCH_ENTITIES];

    return (gather(s, k, ids));
}

/*
** Spawns the entities, and attaches a random set of the types to each. The set
** of the Not term has the least rows in most seeds.
*/
bool match_carry(plan_world_t *w, match_world_t *s, rules_rng_t *r)
{
    uint64_t ids[MATCH_ENTITIES];
    uint32_t n;

    if (bridge_spawn(w->h.w, "pa:one@0.1.0", s->ids, MATCH_ENTITIES))
        return (false);
    for (uint32_t i = 0; i < MATCH_ENTITIES; i++) {
        s->carry[i] = (uint8_t)rules_below(r, 1u << (MATCH_TYPES
            + MATCH_SETS));
        if (rules_below(r, 4))
            s->carry[i] &= (uint8_t)~(1u << (MATCH_TYPES + 1));
    }
    for (uint32_t k = 0; k < MATCH_TYPES + MATCH_SETS; k++) {
        n = gather(s, k, ids);
        if (n && !schedule_attach(w, ids, n, k))
            return (false);
    }
    return (true);
}
