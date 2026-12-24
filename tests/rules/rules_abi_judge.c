/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_abi.h"

/* Whether the line from s to end is the pattern, where * is any text. */
static bool is_like(const char *p, const char *s, const char *end)
{
    const char *star = nullptr;
    const char *back = s;

    while (s < end) {
        if (*p == '*') {
            star = p++;
            back = s;
        } else if (*p && *p == *s) {
            p++;
            s++;
        } else if (!star)
            return (false);
        else {
            p = star + 1;
            s = ++back;
        }
    }
    while (*p == '*')
        p++;
    return (!*p);
}

/* Whether a line that the world said in this trial is the pattern. */
bool abi_said(const abi_world_t *x, const char *pattern)
{
    const char *at = x->heard;
    const char *end;

    while (*at) {
        end = strchr(at, '\n');
        if (!end)
            return (false);
        if (is_like(pattern, at, end))
            return (true);
        at = end + 1;
    }
    return (false);
}

/* Whether each allocation is on 8 bytes and apart from each other one. */
static bool is_apart(const abi_world_t *x)
{
    uint64_t a;
    uint64_t b;

    for (uint32_t i = 0; i < x->allocs; i++) {
        a = x->at[i];
        if ((uint32_t)a % 8 || !(a >> 32))
            return (false);
        for (uint32_t k = 0; k < i; k++) {
            b = x->at[k];
            if ((uint32_t)a < (uint32_t)b + (b >> 32)
                && (uint32_t)b < (uint32_t)a + (a >> 32))
                return (false);
        }
    }
    return (x->allocs > 0);
}

/* Says why a trial failed, with what the world said. */
bool abi_say_fault(rules_try_t *t, const abi_world_t *x, const char *what)
{
    snprintf(t->why, sizeof(t->why), "%s; the world said: %.300s", what,
        x->heard);
    for (char *c = t->why; *c; c++)
        if (*c == '\n')
            *c = '|';
    return (false);
}

/*
** Judges a plan that loaded, after 2 frames: a fault in act fails act with
** its text and changes no type or system; a twin says no warning, lists its
** systems, runs the one it named and keeps its allocations.
*/
bool abi_judge_run(abi_world_t *x, const abi_plan_t *p, rules_try_t *t,
    int before)
{
    char want[320];
    int types = bridge_count_types(x->h.w);
    int systems = bridge_list_systems(x->h.w, nullptr, 0);

    host_run_frames_unsaid(x->h.w, 2);
    snprintf(want, sizeof(want), "system 'act' failed: %s", p->why);
    if (p->where == ABI_IN_ACT && !abi_said(x, want))
        return (abi_say_fault(t, x, "act did not fail as the fault says"));
    if (p->where == ABI_IN_ACT && (types != bridge_count_types(x->h.w)
        || systems != bridge_list_systems(x->h.w, nullptr, 0)))
        return (abi_say_fault(t, x, "the refused call changed a type or system"));
    if (p->where == ABI_IN_ACT)
        return (true);
    if (x->warned || systems != before + (int)p->systems)
        return (abi_say_fault(t, x, "the twin warned, or lacks a system"));
    if (p->ran && !abi_said(x, p->ran))
        return (abi_say_fault(t, x, "the system of the twin did not run"));
    if (p->kept && (!abi_said(x, "kept") || !is_apart(x)))
        return (abi_say_fault(t, x, "the allocations were not kept apart"));
    return (true);
}
