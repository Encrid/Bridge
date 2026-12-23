/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_abi.h"

/* An attach of other:Thing, which the module may only read. */
void abi_make_attach_ungranted(abi_plan_t *p,
    [[maybe_unused]] rules_rng_t *r, uint32_t place, bool bad)
{
    uint32_t thing = abi_thing(p);
    abi_step_t s = { { ABI_ATTACH, place, ABI_LAST_ID, bad ? thing : 0,
        BRIDGE_ZEROED }, 5 };

    abi_spawn_one(p, place);
    abi_step(p, &s);
    if (bad)
        abi_why(p, place ? ABI_IN_ACT : ABI_AT_LOAD,
            "it may not attach 'other:Thing': no "
            "grant says so");
}

/*
** An attach whose value is outside the scratch: below it at init, or
** across its end in act.
*/
void abi_make_value_outside(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad)
{
    float value[2] = { (float)rules_below(r, 100), 1.0f };
    abi_step_t s = { { ABI_ATTACH, place, ABI_LAST_ID, 0, bad
        ? abi_outside(r, place, sizeof(value)) : abi_blob(p, value,
            sizeof(value)) }, 5 };

    abi_spawn_one(p, place);
    abi_step(p, &s);
    if (bad)
        abi_why(p, place ? ABI_IN_ACT : ABI_AT_LOAD,
            "attach: the value lies outside the "
            "scratch arena");
}

/*
** Allocations that fit the persistent share, then 1 that does not. A twin
** checks at the next run of act that each allocation kept its bytes.
*/
void abi_make_alloc_exhausted(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad)
{
    uint32_t left = 8 * (2 + rules_below(r, 7));
    abi_step_t s = { { ABI_ALLOC, place, 0 }, 3 };
    abi_step_t check = { { ABI_CHECK, place + 1 }, 2 };

    p->persistent = left;
    for (uint32_t i = 0; i < 3 && left >= 8; i++) {
        s.words[2] = 1 + rules_below(r, left);
        left -= ((uint32_t)s.words[2] + 7) & ~7u;
        abi_step(p, &s);
    }
    s.words[2] = left + 1 + rules_below(r, 16);
    if (bad) {
        abi_step(p, &s);
        abi_why(p, place ? ABI_IN_ACT : ABI_AT_LOAD,
            "alloc: its persistent of %lld bytes is "
            "exhausted", (long long)p->persistent);
    } else
        abi_step(p, &check);
    p->kept = !bad;
}

/* Spawns more than the module stated between 2 barriers. */
void abi_make_spawn_used_up(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad)
{
    uint32_t most = 1 + rules_below(r, 6);
    abi_step_t s = { { ABI_SPAWN, place, most + (bad ? 1 : 0) }, 3 };

    p->spawns = most;
    abi_step(p, &s);
    if (bad)
        abi_why(p, place ? ABI_IN_ACT : ABI_AT_LOAD,
            "spawn: its spawns of %u between two "
            "barriers are used up", most);
}

/* A spawn of a module that stated that it spawns nothing. */
void abi_make_spawn_none(abi_plan_t *p, [[maybe_unused]] rules_rng_t *r,
    uint32_t place, bool bad)
{
    abi_step_t s = { { ABI_SPAWN, place, 1 }, 3 };

    p->spawns = bad ? BRIDGE_NONE : 1;
    abi_step(p, &s);
    if (bad)
        abi_why(p, place ? ABI_IN_ACT : ABI_AT_LOAD,
            "spawn: it stated that it spawns "
            "nothing");
}
