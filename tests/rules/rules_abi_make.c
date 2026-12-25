/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_abi.h"

/* A valid declaration of a struct of 2 floats. */
abi_decl_t abi_pos(const char *name)
{
    return ((abi_decl_t){ name, 0, ABI_RAW, BRIDGE_STRUCT, 8, 4,
        ABI_POS_DESC, BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE });
}

/* A valid declaration of a tag. */
abi_decl_t abi_tag(const char *name)
{
    return ((abi_decl_t){ name, 0, ABI_RAW, BRIDGE_TAG, 0, 1, nullptr,
        BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE });
}

/* An enum whose text can also be the text of a bitmask. */
abi_decl_t abi_kinds(void)
{
    abi_decl_t d = abi_pos("plan:Kinds");

    d.kind = BRIDGE_ENUM;
    d.size = 1;
    d.align = 1;
    d.desc = "uint8_t { A = 1, B = 2 }";
    return (d);
}

/* A valid statement of 1 term that reads the slot. */
abi_sub_t abi_sub(const char *name, uint32_t events, uint32_t slot)
{
    abi_sub_t s = { name, events, ABI_RAW, ABI_RAW, ABI_RAW, ABI_RAW, {},
        1, {}, 0, events != 0 };

    s.terms[0] = (bridge_term_t){ slot, BRIDGE_READ, BRIDGE_AND, 0 };
    return (s);
}

/*
** An offset of len bytes that is not inside the scratch, and that the
** module can read: below the scratch (place 0), or across its end (place 1).
*/
int64_t abi_outside(rules_rng_t *r, uint32_t place, uint32_t len)
{
    if (place == 0)
        return (rules_below(r, ABI_SCRATCH_AT - len + 1));
    return (ABI_SCRATCH_AT + ABI_SCRATCH - 1 - rules_below(r, len - 1));
}

/* A seeded name of a type, ns:<code><n>, kept in the plan. */
void abi_name(abi_plan_t *p, rules_rng_t *r, const char *ns,
    const char *code)
{
    snprintf(p->name, sizeof(p->name), "%s:%s%u", ns, code,
        rules_below(r, 4));
}
