/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_abi.h"

/* A struct or a tag whose on_unload is unset. */
void abi_make_on_unload_unset(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d = abi_either(p, r, "L");

    if (bad) {
        d.on_unload = 0;
        abi_why(p, ABI_AT_LOAD, "type '%s': on_unload is unset", p->name);
    }
    (void)abi_declare_plan(p, &d, 0);
}

/* A declare in a run of act, after init. */
void abi_make_declare_late(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d;

    abi_name(p, r, "plan", "W");
    d = abi_pos(p->name);
    if (bad)
        abi_why(p, ABI_IN_ACT, "declare is called outside init");
    (void)abi_declare_plan(p, &d, bad ? 1 : 0);
}

/* A struct of other bytes or of another alignment than its descriptor. */
void abi_make_size_other(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d;
    bool longer = rules_below(r, 2);

    abi_name(p, r, "plan", "Q");
    d = abi_pos(p->name);
    if (bad) {
        d.size = longer ? 8 + 4 * (1 + rules_below(r, 4)) : 8;
        d.align = longer ? 4 : 8;
        abi_why(p, ABI_AT_LOAD, "type '%s' is %u bytes aligned to %u in the "
            "module and 8 aligned to 4 by its descriptor", p->name, d.size,
            d.align);
    }
    (void)abi_declare_plan(p, &d, 0);
}

/*
** A statement of the entry outside the scratch, or a valid one: a type, a
** system or an observer.
*/
static void make_stated(abi_plan_t *p, rules_rng_t *r, uint32_t place[2],
    bool bad)
{
    static const char *const names[3] = { "declare", "add_system",
        "observe" };
    static const uint32_t sizes[3] = { sizeof(bridge_declaration_t),
        sizeof(bridge_system_statement_t), sizeof(bridge_observer_statement_t)
    };
    uint32_t entry = place[1];
    abi_step_t s = { { ABI_RAW_DECLARE + entry, 0, abi_outside(r, place[0],
        sizes[entry]), sizes[entry] }, 4 };
    abi_decl_t d = abi_pos("plan:V0");
    uint32_t events = entry == 2 ? BRIDGE_ON_ENTER : 0;
    abi_sub_t sub;

    if (bad) {
        abi_step(p, &s);
        abi_why(p, ABI_AT_LOAD, "%s: what it states lies outside the "
            "scratch arena", names[entry]);
    } else if (entry == 0)
        (void)abi_declare_plan(p, &d, 0);
    else {
        sub = abi_sub(abi_free_name(p, r, events), events, 0);
        abi_subscribe_plan(p, &sub, 0);
    }
}

void abi_make_declare_stated(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad)
{
    make_stated(p, r, (uint32_t[2]){ place, 0 }, bad);
}

/*
** A type whose descriptor stops at a name that is no type. Its size and its
** alignment are 0, as nothing of the descriptor counts: no other field fails.
*/
void abi_make_unread(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d;

    abi_name(p, r, "plan", "G");
    d = abi_pos(p->name);
    if (bad) {
        d.size = 0;
        d.align = 0;
        d.desc = rules_below(r, 2) ? "{ Gone x; }" : "{ float x; Gone y; }";
        abi_why(p, ABI_AT_LOAD, "type '%s': its descriptor says 'Gone', "
            "which is neither a type a field can be nor one its namespace "
            "has declared", p->name);
    }
    (void)abi_declare_plan(p, &d, 0);
}
