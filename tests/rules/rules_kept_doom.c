/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept_doom.h"

static const char ME[] = "pa:one@0.1.0";

static bool open_world(doom_t *s, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    plan_t p = {};

    plan_add(&p, "t 1 1 16 8 pa:T0 { bridge_ref_clear_t a; "
        "bridge_ref_cascade_t b; }");
    plan_add(&p, "t 9 1 16 8 pa:T1 { bridge_ref_clear_t a; "
        "bridge_ref_cascade_t b; }");
    plan_add(&p, "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE);
    s->w.wide = true;
    if (plan_open(&s->w) || plan_load(&s->w, &p, &m)
        || bridge_spawn(s->w.h.w, ME, s->ids, DOOM_ENTITIES))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    s->types[0] = plan_find_type(s->w.h.w, "pa:T0");
    s->types[1] = plan_find_type(s->w.h.w, "pa:T1");
    return (true);
}

/* Attaches values that name random entities, and some that name none. */
static bool fill(doom_t *s, rules_rng_t *r)
{
    uint64_t values[DOOM_ENTITIES][2][2];
    bridge_edit_t edits[2 * DOOM_ENTITIES];
    uint32_t name;
    uint32_t n = 0;

    for (uint32_t i = 0; i < 2 * DOOM_ENTITIES; i++) {
        s->has[i / 2][i % 2] = rules_below(r, 3) >= i % 2 + 1;
        if (!s->has[i / 2][i % 2])
            continue;
        for (uint32_t f = 0; f < 2; f++) {
            name = rules_below(r, 4) ? 1 + rules_below(r, DOOM_ENTITIES) : 0;
            s->names[i / 2][i % 2][f] = name;
            values[i / 2][i % 2][f] = name ? s->ids[name - 1] : 0;
        }
        edits[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[i % 2],
            s->ids[i / 2], values[i / 2][i % 2] };
    }
    return (!bridge_write(s->w.h.w, ME, edits, n));
}

/* An entity goes. It stays as a husk if it has the type that stays. */
static void end(doom_t *s, uint32_t e)
{
    if (s->state[e] != DOOM_ALIVE)
        return;
    s->state[e] = s->has[e][1] ? DOOM_HUSK : DOOM_DEAD;
    s->husks += s->has[e][1];
}

/* Each living entity whose field of cascade names a dead one goes, in turn. */
static bool follow(doom_t *s)
{
    uint32_t name;
    bool more = false;

    for (uint32_t i = 0; i < 2 * DOOM_ENTITIES; i++) {
        name = s->has[i / 2][i % 2] ? s->names[i / 2][i % 2][1] : 0;
        if (s->state[i / 2] != DOOM_ALIVE || !name
            || s->state[name - 1] != DOOM_DEAD)
            continue;
        end(s, i / 2);
        more = true;
    }
    return (more);
}

static bool try_world(doom_t *s, rules_rng_t *r, rules_try_t *t)
{
    bridge_edit_t edits[3];
    const uint32_t count = 1 + rules_below(r, 3);
    uint32_t e;

    if (!open_world(s, t) || !fill(s, r))
        return (kept_fail(t, "no values: %s", plan_heard.error));
    for (uint32_t i = 0; i < count; i++) {
        e = rules_below(r, DOOM_ENTITIES);
        edits[i] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[e],
            nullptr };
        end(s, e);
    }
    while (follow(s))
        continue;
    plan_forget();
    if (bridge_write(s->w.h.w, ME, edits, count) == 1)
        return (kept_fail(t, "no destroy: %s", plan_heard.error));
    return (doom_judge(s, t));
}

/*
** A barrier ends, whatever the entities name: a cascade goes on until no
** living entity names a dead one in a field of cascade, and a husk stays.
** A field of clear that names a dead entity becomes 0, but the removed value
** of an observer has the name: docs/extern/bridge_abi.h.md, *References* and
** *Removed values*.
*/
bool rules_doom(rules_try_t *t)
{
    static doom_t s;
    rules_rng_t r = { t->seed ^ 0xe7037ed1a0b428dbull };
    uint32_t husks = 0;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 32; i++) {
        s = (doom_t){};
        ok = try_world(&s, &r, t);
        husks += s.husks;
        plan_close(&s.w);
    }
    return (ok && (husks || kept_fail(t, "no entity became a husk")));
}
