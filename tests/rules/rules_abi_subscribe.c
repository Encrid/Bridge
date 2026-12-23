/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_abi.h"

void abi_make_add_system_stated(abi_plan_t *p, rules_rng_t *r,
    uint32_t place, bool bad)
{
    abi_step_t s = { { ABI_RAW_ADD_SYSTEM, 0, abi_outside(r, place,
        sizeof(bridge_system_statement_t)),
        sizeof(bridge_system_statement_t) }, 4 };
    abi_sub_t sub = abi_sub(abi_free_name(p, r, 0), 0, 0);

    if (!bad) {
        abi_subscribe_plan(p, &sub, 0);
        return;
    }
    abi_step(p, &s);
    abi_why(p, ABI_AT_LOAD, "add_system: what it states lies outside the "
        "scratch arena");
}

void abi_make_observe_stated(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad)
{
    abi_step_t s = { { ABI_RAW_OBSERVE, 0, abi_outside(r, place,
        sizeof(bridge_observer_statement_t)),
        sizeof(bridge_observer_statement_t) }, 4 };
    abi_sub_t sub = abi_sub("hear", BRIDGE_ON_ENTER, 0);

    if (!bad) {
        abi_subscribe_plan(p, &sub, 0);
        return;
    }
    abi_step(p, &s);
    abi_why(p, ABI_AT_LOAD, "observe: what it states lies outside the "
        "scratch arena");
}

/* A term that writes other:Thing, which the module may only read. */
void abi_make_term_write(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    uint32_t thing = abi_thing(p);
    uint32_t events;
    const char *what = abi_subscriber(r, &events);
    abi_sub_t s = abi_sub(abi_free_name(p, r, events), events, thing);

    if (bad) {
        s.terms[0].access = BRIDGE_WRITE;
        abi_why(p, ABI_AT_LOAD, "%s '%s' may not write 'other:Thing': no "
            "grant says so", what, s.name);
    }
    abi_subscribe_plan(p, &s, 0);
}

/* Declares 2 tags of the module, which act does not change. Gives the first. */
static uint32_t declare_own(abi_plan_t *p)
{
    abi_decl_t one = abi_tag("plan:OwnOne");
    abi_decl_t two = abi_tag("plan:OwnTwo");
    uint32_t first = abi_declare_plan(p, &one, 0);

    (void)abi_declare_plan(p, &two, 0);
    return (first);
}

/* A change of other:Thing, which the module may only read. */
void abi_make_change_ungranted(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    uint32_t thing = abi_thing(p);
    uint32_t own = declare_own(p);
    uint32_t events;
    const char *what = abi_subscriber(r, &events);
    abi_sub_t s = abi_sub(abi_free_name(p, r, events), events, 0);

    s.changes[0] = bad ? thing : own;
    s.change_count = 1;
    if (bad)
        abi_why(p, ABI_AT_LOAD, "%s '%s' may not attach or detach "
            "'other:Thing': no grant says so", what, s.name);
    abi_subscribe_plan(p, &s, 0);
}

/* More changes than the module declared types, each of a declared slot. */
void abi_make_many_changes(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    uint32_t events;
    const char *what = abi_subscriber(r, &events);
    abi_sub_t s = abi_sub(abi_free_name(p, r, events), events, 0);
    uint32_t own = declare_own(p);
    uint32_t types = p->declared;

    s.change_count = bad ? types + 1 + rules_below(r, 3)
        : 1 + rules_below(r, types);
    for (uint32_t i = 0; i < s.change_count; i++)
        s.changes[i] = own + rules_below(r, 2);
    if (bad)
        abi_why(p, ABI_AT_LOAD, "a%s %s states %u changes, and the module "
            "declared %u types", events ? "n" : "", what, s.change_count,
            types);
    abi_subscribe_plan(p, &s, 0);
}
