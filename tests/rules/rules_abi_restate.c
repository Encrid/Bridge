/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_abi.h"

/*
** A type of the anchor stated as a message. The refusal names "a message",
** the last name of the storage layouts.
*/
void abi_make_storage_message(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d;

    snprintf(p->name, sizeof(p->name), "plan:Shared%u", rules_below(r, 3));
    d = abi_pos(p->name);
    if (bad) {
        d.storage = BRIDGE_MESSAGE;
        abi_why(p, ABI_AT_LOAD, "type '%s' is stated as a message here, and "
            "it was declared as a table. It is also declared by "
            "'plan:anchor@0.1.0'", p->name);
    }
    (void)abi_declare_plan(p, &d, 0);
}
