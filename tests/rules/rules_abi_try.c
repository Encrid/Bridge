/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "rules_abi.h"

/* A refused load says the text of its fault and keeps the world as it was. */
static bool judge_refused(abi_world_t *x, const abi_plan_t *p,
    rules_try_t *t, rules_bytes_t before)
{
    char want[400];
    const char *identity = x->h.what;
    rules_bytes_t after = rules_take(x->h.w, -1);
    bool same;

    snprintf(want, sizeof(want), "module '%s' did not load: %s", identity,
        p->why);
    same = rules_same(before, after, t, "after a refused load");
    free(after.at);
    if (!abi_said(x, want))
        return (abi_say_fault(t, x, "the load was not refused as the fault "
            "says"));
    return (same);
}

/* Unloads the module of the trial, and claims that only the anchor stays. */
static bool unload(abi_world_t *x, rules_try_t *t)
{
    if (bridge_unload(x->h.w, x->h.what))
        return (abi_say_fault(t, x, "the unload was refused"));
    if (bridge_list_modules(x->h.w, nullptr, 0) != 1)
        return (abi_say_fault(t, x, "the module stayed after its unload"));
    return (true);
}

/*
** Loads the plan as a new module and judges the outcome: a fault at load is
** refused, and any other plan loads and is judged after 2 frames.
*/
bool abi_try(abi_world_t *x, abi_plan_t *p, rules_try_t *t)
{
    static char identity[32];
    rules_bytes_t before = rules_take(x->h.w, -1);
    int systems = bridge_list_systems(x->h.w, nullptr, 0);
    int got;
    bool ok;

    snprintf(identity, sizeof(identity), "plan:t%u@0.1.0", x->loads++);
    x->h.what = identity;
    abi_forget(x);
    got = abi_load(x, p, identity);
    if (got)
        ok = p->where == ABI_AT_LOAD ? judge_refused(x, p, t, before)
            : abi_say_fault(t, x, "the plan did not load");
    else if (p->where == ABI_AT_LOAD)
        ok = abi_say_fault(t, x, "the fault loaded");
    else
        ok = abi_judge_run(x, p, t, systems) && unload(x, t);
    free(before.at);
    return (ok);
}
