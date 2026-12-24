/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_abi.h"

/* A system or an observer of the name act, which the base registered. */
void abi_make_name_twice(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    uint32_t events = 0;
    abi_sub_t s;

    (void)abi_subscriber(r, &events);
    s = abi_sub(bad ? "act" : abi_free_name(p, r, events), events, 0);
    if (bad)
        abi_why(p, ABI_AT_LOAD, "'act' is registered twice");
    abi_subscribe_plan(p, &s, 0);
}

/* An add_system in a run of act, after init. */
void abi_make_add_system_late(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_sub_t s = abi_sub(abi_free_name(p, r, 0), 0, 0);

    if (bad)
        abi_why(p, ABI_IN_ACT, "add_system is called outside init");
    abi_subscribe_plan(p, &s, bad ? 1 : 0);
}

/* An observe in a run of act, after init. */
void abi_make_observe_late(abi_plan_t *p, [[maybe_unused]] rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_sub_t s = abi_sub("hear", BRIDGE_ON_ENTER, 0);

    if (bad)
        abi_why(p, ABI_IN_ACT, "observe is called outside init");
    abi_subscribe_plan(p, &s, bad ? 1 : 0);
}

/* An observer whose events are unset, or name a bit there is not. */
void abi_make_events_unset(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_sub_t s = abi_sub("hear", BRIDGE_ON_ENTER, 0);
    bool unset = rules_below(r, 2);

    s.events = 1 + rules_below(r, 7);
    if (bad) {
        s.events = unset ? 0 : 16u << rules_below(r, 8);
        abi_why(p, ABI_AT_LOAD, "observe: its events are unset, or name one "
            "there is not");
    }
    abi_subscribe_plan(p, &s, 0);
}

/* A name of a system or an observer outside the scratch. */
void abi_make_subscriber_outside(abi_plan_t *p, rules_rng_t *r,
    uint32_t place, bool bad)
{
    uint32_t events;
    const char *what = abi_subscriber(r, &events);
    abi_sub_t s = abi_sub(abi_free_name(p, r, events), events, 0);

    if (bad) {
        s.name_at = abi_outside(r, place, (uint32_t)strlen(s.name));
        abi_why(p, ABI_AT_LOAD, "%s: a name, a term or a change lies "
            "outside the scratch arena", what);
    }
    abi_subscribe_plan(p, &s, 0);
}
