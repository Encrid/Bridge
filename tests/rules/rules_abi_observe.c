/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_abi.h"

/* An observer of no term. */
void abi_make_no_term(abi_plan_t *p, [[maybe_unused]] rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_sub_t s = abi_sub("hear", BRIDGE_ON_ENTER, 0);

    if (bad) {
        s.term_count = 0;
        abi_why(p, ABI_AT_LOAD, "observer 'hear' has no term, and so "
            "nothing to observe");
    }
    abi_subscribe_plan(p, &s, 0);
}

/* An observer of a reserved name: init, shutdown or reload. */
void abi_make_reserved_name(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    static const char *const names[3] = { "init", "shutdown", "reload" };
    abi_sub_t s = abi_sub(bad ? names[rules_below(r, 3)] : "hear",
        BRIDGE_ON_ENTER, 0);

    if (bad)
        abi_why(p, ABI_AT_LOAD, "'%s' is a reserved name, and no observer "
            "may take it", s.name);
    abi_subscribe_plan(p, &s, 0);
}

/* An alloc of a module that stated that it keeps nothing. */
void abi_make_alloc_none(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad)
{
    abi_step_t s = { { ABI_ALLOC, place, 8 * (1 + rules_below(r, 8)) }, 3 };

    p->persistent = bad ? BRIDGE_NONE : 64;
    abi_step(p, &s);
    if (bad)
        abi_why(p, place ? ABI_IN_ACT : ABI_AT_LOAD,
            "alloc: it stated that "
            "it keeps nothing in the persistent arena");
}

/* Spawns an entity at init (place 0) or in act (place 1). */
void abi_spawn_one(abi_plan_t *p, uint32_t place)
{
    abi_step_t s = { { ABI_SPAWN, place, 1 }, 3 };

    p->spawns = 1;
    abi_step(p, &s);
}

/* An attach of a value to the tag plan:Flag. */
void abi_make_tag_value(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad)
{
    uint32_t value = rules_below(r, 1000);
    abi_step_t s = { { ABI_ATTACH, place, ABI_LAST_ID, 1, bad ? abi_blob(p,
        &value, sizeof(value)) : BRIDGE_ZEROED }, 5 };

    abi_spawn_one(p, place);
    abi_step(p, &s);
    if (bad)
        abi_why(p, place ? ABI_IN_ACT : ABI_AT_LOAD,
            "attach: 'plan:Flag' is "
            "a tag, and is handed a value");
}
