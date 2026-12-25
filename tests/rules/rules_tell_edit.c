/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_schedule.h"

static uint32_t pick_alive(const tell_world_t *s, rules_rng_t *r)
{
    uint32_t e = rules_below(r, TELL_ENTITIES);

    while (!s->alive[e])
        e = (e + 1) % TELL_ENTITIES;
    return (e);
}

/* Step 0 attaches T0 to each entity, and step 2 attaches it again. */
static uint32_t attach_all(tell_world_t *s, tell_edit_t *x, rules_rng_t *r)
{
    for (uint32_t e = 0; e < TELL_ENTITIES; e++)
        x[e] = (tell_edit_t){ BRIDGE_EDIT_ATTACH, e, 0,
            1 + rules_below(r, 1000) };
    (void)s;
    return (TELL_ENTITIES);
}

/*
** A random edit of entity e: an attach of T0 or T1, or a detach of one it
** has.
*/
static void pick_edit(const tell_world_t *s, uint32_t e, tell_edit_t *x,
    rules_rng_t *r)
{
    uint32_t type = rules_below(r, 2);
    bool detach = rules_below(r, 2) && s->has[e][type];

    *x = (tell_edit_t){ detach ? BRIDGE_EDIT_DETACH : BRIDGE_EDIT_ATTACH, e,
        type, 1 + rules_below(r, 1000) };
}

/*
** The edits of a step. 0 and 2 attach T0 to each, 1 attaches T1 to half,
** the last destroys 2, and the others edit 4 entities in a row.
*/
uint32_t tell_make_step(tell_world_t *s, uint32_t step, tell_edit_t *x,
    rules_rng_t *r)
{
    uint32_t e;

    if (step == 0 || step == 2)
        return (attach_all(s, x, r));
    if (step == 1) {
        for (uint32_t e = 0; e < TELL_ENTITIES / 2; e++)
            x[e] = (tell_edit_t){ BRIDGE_EDIT_ATTACH, 2 * e, 1, 7 };
        return (TELL_ENTITIES / 2);
    }
    if (step == 8) {
        x[0] = (tell_edit_t){ BRIDGE_EDIT_DESTROY, pick_alive(s, r), 0, 0 };
        x[1] = (tell_edit_t){ BRIDGE_EDIT_DESTROY, (x[0].e + 1)
            % TELL_ENTITIES, 0, 0 };
        return (2);
    }
    e = pick_alive(s, r);
    for (uint32_t i = 0; i < 4; i++)
        pick_edit(s, (e + i) % TELL_ENTITIES, &x[i], r);
    return (4);
}
