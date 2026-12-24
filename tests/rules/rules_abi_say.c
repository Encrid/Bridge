/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_abi.h"

const char ABI_POS_DESC[] = "{ float x; float y; }";
const char ABI_WIDE_DESC[] = "{ float x; float y; float z; }";
const char ABI_MARK_DESC[] = "{ uint32_t by; }";

/*
** States what the plan must give: a refusal at load or in a run of act,
** with a text where each * stands for any text.
*/
void abi_why(abi_plan_t *p, enum abi_where where, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vsnprintf(p->why, sizeof(p->why), format, args);
    va_end(args);
    p->where = where;
}

/* Declares other:Thing, which the module may read, and not write. */
uint32_t abi_thing(abi_plan_t *p)
{
    abi_decl_t d = { "other:Thing", 0, ABI_RAW, BRIDGE_STRUCT, 4, 4,
        ABI_MARK_DESC, BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE };

    return (abi_declare_plan(p, &d, 0));
}

/* A system or an observer, by the seed: its word and its events. */
const char *abi_subscriber(rules_rng_t *r, uint32_t *events)
{
    *events = rules_below(r, 2) ? BRIDGE_ON_ENTER : 0;
    return (*events ? "observer" : "system");
}

/*
** A name that the module exports and the plan did not take yet. A system
** of it must run at the next frame.
*/
const char *abi_free_name(abi_plan_t *p, rules_rng_t *r, uint32_t events)
{
    const char *name = rules_below(r, 2) ? "walk" : "look";

    if (events)
        return ("hear");
    p->ran = name[0] == 'w' ? "ran walk" : "ran look";
    return (name);
}

/* A valid declaration of a struct or a tag, by the seed, of a new name. */
abi_decl_t abi_either(abi_plan_t *p, rules_rng_t *r, const char *code)
{
    bool tag = rules_below(r, 2);

    abi_name(p, r, "plan", code);
    strncat(p->name, tag ? "T" : "S", sizeof(p->name) - strlen(p->name) - 1);
    return (tag ? abi_tag(p->name) : abi_pos(p->name));
}
