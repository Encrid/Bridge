/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_schedule.h"

/* The terms of the observer: 0 And T0, 1 And T0 And T1, 2 And T0 Not T1. */
static bool is_matched(const tell_world_t *s, const bool *has)
{
    if (!has[0])
        return (false);
    if (s->terms == 1)
        return (has[1]);
    return (s->terms != 2 || !has[1]);
}

/* Keeps what each entity holds at the start of the barrier. */
void tell_begin(tell_world_t *s)
{
    for (uint32_t e = 0; e < TELL_ENTITIES; e++)
        for (uint32_t k = 0; k < 2; k++) {
            s->was[e][k] = s->alive[e] && s->has[e][k];
            s->held[e][k] = s->value[e][k];
            s->attached[e][k] = false;
        }
}

/* Applies 1 edit of the host, as the barrier applies it, in order. */
void tell_apply(tell_world_t *s, const tell_edit_t *x)
{
    if (!s->alive[x->e])
        return;
    if (x->kind == BRIDGE_EDIT_DESTROY) {
        s->alive[x->e] = false;
        s->has[x->e][0] = false;
        s->has[x->e][1] = false;
        return;
    }
    s->has[x->e][x->type] = x->kind == BRIDGE_EDIT_ATTACH;
    if (x->kind != BRIDGE_EDIT_ATTACH)
        return;
    s->value[x->e][x->type] = x->value;
    s->attached[x->e][x->type] = true;
}

/*
** The events of entity e at the barrier: docs/extern/bridge_abi.h.md,
** observe. Enter if it now matches and did not, Attach if it matches and
** got an attach of a type of a term that is no Not, Leave if it no longer
** matches.
*/
uint32_t tell_get_owed(const tell_world_t *s, uint32_t e)
{
    bool was = is_matched(s, s->was[e]);
    bool is = s->alive[e] && is_matched(s, s->has[e]);
    uint32_t owed = was ? 0 : BRIDGE_ON_ENTER;

    if (!is)
        return (was ? BRIDGE_ON_LEAVE : 0);
    if (s->attached[e][0] || (s->terms == 1 && s->attached[e][1]))
        owed |= BRIDGE_ON_ATTACH;
    return (owed);
}
