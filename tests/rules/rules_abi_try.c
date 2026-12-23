/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_abi.h"

typedef struct {
    bridge_budget_t used;
    int modules;
    int types;
    int systems;
    rules_bytes_t image;
} abi_held_t;

/*
** What the world holds. A refused load gives the ids of its spawns back, but
** the free ids are in the image, so a plan that spawns compares no image.
*/
static abi_held_t take_held(bridge_world_t *w, const abi_plan_t *p)
{
    abi_held_t held = {};

    (void)bridge_usage(w, &held.used, nullptr);
    held.modules = bridge_list_modules(w, nullptr, 0);
    held.types = bridge_count_types(w);
    held.systems = bridge_list_systems(w, nullptr, 0);
    if (p->spawns == BRIDGE_NONE)
        held.image = rules_take(w, -1);
    return (held);
}

/* A refused load says the text of its fault and leaves nothing behind. */
static bool judge_refused(abi_world_t *x, const abi_plan_t *p,
    rules_try_t *t, const abi_held_t *before)
{
    char want[400];
    abi_held_t now = take_held(x->h.w, p);
    bool same = !before->image.at || rules_same(before->image, now.image, t,
        "after a refused load");

    free(now.image.at);
    snprintf(want, sizeof(want), "module '%s' did not load: %s", x->h.what,
        p->why);
    if (!abi_said(x, want))
        return (abi_say_fault(t, x, "the load was not refused as the fault "
            "says"));
    if (memcmp(&now.used, &before->used, sizeof(now.used))
        || now.modules != before->modules || now.types != before->types
        || now.systems != before->systems)
        return (abi_say_fault(t, x, "the refused load left something"));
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
    abi_held_t before = take_held(x->h.w, p);
    int got;
    bool ok;

    snprintf(identity, sizeof(identity), "plan:t%u@0.1.0", x->loads++);
    x->h.what = identity;
    abi_forget(x);
    got = abi_load(x, p, identity);
    if (got)
        ok = p->where == ABI_AT_LOAD ? judge_refused(x, p, t, &before)
            : abi_say_fault(t, x, "the plan did not load");
    else if (p->where == ABI_AT_LOAD)
        ok = abi_say_fault(t, x, "the fault loaded");
    else
        ok = abi_judge_run(x, p, t, before.systems) && unload(x, t);
    free(before.image.at);
    return (ok);
}
