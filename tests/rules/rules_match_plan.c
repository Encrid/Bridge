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

/* Each system has 2 or 3 terms of And, and 0 or 1 of Not, of read. */
void match_plan(match_world_t *s, plan_t *p, rules_rng_t *r)
{
    char terms[64];
    uint32_t k;

    for (uint32_t i = 0; i < MATCH_SYSTEMS; i++) {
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
}

static uint32_t gather(const match_world_t *s, uint32_t k, uint64_t *ids)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < MATCH_ENTITIES; i++)
        if (s->carry[i] >> k & 1)
            ids[n++] = s->ids[i];
    return (n);
}

/* Spawns the entities, and attaches a random set of the types to each. */
bool match_carry(plan_world_t *w, match_world_t *s, rules_rng_t *r)
{
    uint64_t ids[MATCH_ENTITIES];
    uint32_t n;

    if (bridge_spawn(w->h.w, "pa:one@0.1.0", s->ids, MATCH_ENTITIES))
        return (false);
    for (uint32_t i = 0; i < MATCH_ENTITIES; i++)
        s->carry[i] = (uint8_t)(1 + rules_below(r, (1u << MATCH_TYPES) - 1));
    for (uint32_t k = 0; k < MATCH_TYPES; k++) {
        n = gather(s, k, ids);
        if (n && !schedule_attach(w, ids, n, k))
            return (false);
    }
    return (true);
}
