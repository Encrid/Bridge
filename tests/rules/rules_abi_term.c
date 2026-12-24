/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_abi.h"

/* A phase outside the scratch: below it, or across its end. */
void abi_make_phase_outside(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad)
{
    abi_sub_t s = abi_sub(abi_free_name(p, r, 0), 0, 0);

    if (bad) {
        s.phase_at = abi_outside(r, place, 6);
        abi_why(p, ABI_AT_LOAD, "add_system: a phase lies outside the "
            "scratch arena");
    }
    abi_subscribe_plan(p, &s, 0);
}

/*
** Adds a system or an observer of 1 or 2 valid terms, with the term i
** spoiled by the edit, and states the text of the spoiled term.
*/
static void spoil_term(abi_plan_t *p, rules_rng_t *r, bool bad,
    const uint32_t edit[2])
{
    static const char *const says[3] = { ("its access is %u, and there "
        "is read and write"), "its access is unset", "its operator is unset" };
    uint32_t events;
    const char *what = abi_subscriber(r, &events);
    abi_sub_t s = abi_sub(abi_free_name(p, r, events), events, 0);
    uint32_t i;
    char text[64];

    s.term_count = 1 + rules_below(r, 2);
    s.terms[1] = (bridge_term_t){ 1, BRIDGE_READ, BRIDGE_AND, 0 };
    i = rules_below(r, s.term_count);
    if (bad && edit[0] < 2)
        s.terms[i].access = (uint8_t)edit[1];
    if (bad && edit[0] == 2)
        s.terms[i].oper = 0;
    snprintf(text, sizeof(text), says[edit[0]], edit[1]);
    if (bad)
        abi_why(p, ABI_AT_LOAD, "term %u of %s '%s': %s", i, what, s.name,
            text);
    abi_subscribe_plan(p, &s, 0);
}

void abi_make_access_neither(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    spoil_term(p, r, bad, (uint32_t[2]){ 0, 3 + rules_below(r, 253) });
}

void abi_make_access_unset(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    spoil_term(p, r, bad, (uint32_t[2]){ 1, 0 });
}

void abi_make_oper_unset(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    spoil_term(p, r, bad, (uint32_t[2]){ 2, 0 });
}
