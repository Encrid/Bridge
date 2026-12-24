/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_abi.h"

/* A name outside the scratch: below it, or across its end. */
void abi_make_name_outside(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad)
{
    abi_decl_t d;

    abi_name(p, r, "plan", "O");
    d = abi_pos(p->name);
    if (bad) {
        d.name_at = abi_outside(r, place, (uint32_t)strlen(p->name));
        abi_why(p, ABI_AT_LOAD, "declare: a name or a descriptor lies "
            "outside the scratch arena");
    }
    (void)abi_declare_plan(p, &d, 0);
}

/* A struct whose kind is unset. */
void abi_make_kind_unset(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d;

    abi_name(p, r, "plan", "Y");
    d = abi_pos(p->name);
    if (bad) {
        d.kind = 0;
        abi_why(p, ABI_AT_LOAD, "type '%s': its kind is unset", p->name);
    }
    (void)abi_declare_plan(p, &d, 0);
}

/* A name with a zero byte at a seeded place. */
void abi_make_name_zero(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    char name[48];
    abi_decl_t d;

    abi_name(p, r, "plan", "Z");
    memcpy(name, p->name, sizeof(name));
    d = abi_pos(name);
    d.name_len = (uint32_t)strlen(name);
    if (bad) {
        name[rules_below(r, d.name_len)] = '\0';
        abi_why(p, ABI_AT_LOAD, "declare: its name has a zero byte");
    }
    (void)abi_declare_plan(p, &d, 0);
}

/* A tag whose name has no namespace. */
void abi_make_no_namespace(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d;

    abi_name(p, r, "plan", "N");
    if (bad) {
        memmove(p->name, p->name + 5, strlen(p->name + 5) + 1);
        abi_why(p, ABI_AT_LOAD, "type '%s' has no namespace", p->name);
    }
    d = abi_tag(p->name);
    (void)abi_declare_plan(p, &d, 0);
}

/* A struct or a tag whose on_destroy is unset. */
void abi_make_on_destroy_unset(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d = abi_either(p, r, "D");

    if (bad) {
        d.on_destroy = 0;
        abi_why(p, ABI_AT_LOAD, "type '%s': on_destroy is unset", p->name);
    }
    (void)abi_declare_plan(p, &d, 0);
}
