/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept_doom.h"

static const enum bridge_storage KEPTS[3] = { BRIDGE_TABLE,
    BRIDGE_SPARSE_SET, BRIDGE_DIRECT_INDEXED };

static bool open_one(plan_world_t *w, const uint32_t *kept, rules_try_t *t)
{
    static const char DESC[] = "{ bridge_ref_clear_t a; "
        "bridge_ref_cascade_t b; }";
    const plan_module_t m = { .identity = doom_module, .file = "planned" };
    plan_t p = {};

    plan_add(&p, "t 1 %u 16 8 pa:T0 %s", kept[0], DESC);
    plan_add(&p, "t 9 %u 16 8 pa:T1 %s", kept[1], DESC);
    plan_add(&p, "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE);
    w->wide = true;
    return ((!plan_open(w) && !plan_load(w, &p, &m))
        || kept_fail(t, "no world: %s", plan_heard.error));
}

/* Opens a world and its peer, with random storage layouts of both types. */
bool doom_open(doom_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t kept[2] = { KEPTS[rules_below(r, 3)],
        KEPTS[rules_below(r, 3)] };

    if (!open_one(&s->peer, kept, t) || !open_one(&s->w, kept, t))
        return (false);
    if (bridge_spawn(s->w.h.w, doom_module, s->ids, DOOM_ENTITIES))
        return (kept_fail(t, "no entities: %s", plan_heard.error));
    s->types[0] = plan_find_type(s->w.h.w, "pa:T0");
    s->types[1] = plan_find_type(s->w.h.w, "pa:T1");
    return (true);
}
