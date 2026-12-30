/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_abi.h"

static const char ABI_ALSO[] = ". It is also used by 'plan:anchor@0.1.0'";

/* A type of the anchor, with another layout: 3 floats or 1 integer. */
void abi_make_other_layout(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d;
    bool wide = rules_below(r, 2);

    snprintf(p->name, sizeof(p->name), "plan:Shared%u", rules_below(r, 3));
    d = abi_pos(p->name);
    if (bad) {
        d.size = wide ? 12 : 4;
        d.desc = wide ? ABI_WIDE_DESC : ABI_MARK_DESC;
        abi_why(p, ABI_AT_LOAD, "type '%s' has another component layout "
            "here: fingerprint *, and it was declared with *%s", p->name,
            ABI_ALSO);
    }
    (void)abi_declare_plan(p, &d, 0);
}

/*
** A storage layout left unset (place 0), or a type of the anchor stated
** as another storage layout (place 1).
*/
void abi_make_storage(abi_plan_t *p, rules_rng_t *r, uint32_t place,
    bool bad)
{
    static const char *const names[5] = { "a sparse set", "a toggle",
        "direct-indexed", "a singleton", "a message" };
    uint32_t other = rules_below(r, 5);
    abi_decl_t d;

    if (place)
        snprintf(p->name, sizeof(p->name), "plan:Shared%u",
            rules_below(r, 3));
    else
        abi_name(p, r, "plan", "S");
    d = abi_pos(p->name);
    if (bad)
        d.storage = place ? BRIDGE_SPARSE_SET + other : 0;
    if (bad && place)
        abi_why(p, ABI_AT_LOAD, "type '%s' is stated as %s here, and it was "
            "declared as a table%s", p->name, names[other], ABI_ALSO);
    else if (bad)
        abi_why(p, ABI_AT_LOAD, "type '%s': its storage layout is unset",
            p->name);
    (void)abi_declare_plan(p, &d, 0);
}

/*
** A type of another namespace, which no grant names. It can begin as the namespace
** of the module, or be the start of it.
*/
void abi_make_ungranted(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    static const char *const OTHERS[3] = { "else", "planet", "pla" };
    abi_decl_t d;

    abi_name(p, r, bad ? OTHERS[rules_below(r, 3)] : "plan", "U");
    d = abi_pos(p->name);
    if (bad)
        abi_why(p, ABI_AT_LOAD, "it may not declare '%s': that is another "
            "namespace's, and no grant names it", p->name);
    (void)abi_declare_plan(p, &d, 0);
}

/* A singleton that states BRIDGE_ON_DESTROY_KEEP. */
void abi_make_singleton_keep(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d = abi_either(p, r, "K");

    d.storage = BRIDGE_SINGLETON;
    if (bad) {
        d.on_destroy = BRIDGE_ON_DESTROY_KEEP;
        abi_why(p, ABI_AT_LOAD, "type '%s' is a singleton, and a singleton "
            "states BRIDGE_ON_DESTROY_REMOVE", p->name);
    }
    (void)abi_declare_plan(p, &d, 0);
}

/* A tag with bytes or with a descriptor. */
void abi_make_tag_bytes(abi_plan_t *p, rules_rng_t *r,
    [[maybe_unused]] uint32_t place, bool bad)
{
    abi_decl_t d;
    bool sized = rules_below(r, 2);

    abi_name(p, r, "plan", "B");
    d = abi_tag(p->name);
    if (bad) {
        d.size = sized ? 1 + rules_below(r, 64) : 0;
        d.desc = sized ? nullptr : ABI_POS_DESC;
        abi_why(p, ABI_AT_LOAD, "type '%s' is a tag, and a tag has no bytes "
            "and no descriptor", p->name);
    }
    (void)abi_declare_plan(p, &d, 0);
}
