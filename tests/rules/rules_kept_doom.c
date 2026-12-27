/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept_doom.h"

const char doom_module[] = "pa:one@0.1.0";

/*
** Attaches values that name random entities, and some that name none. In a
** world that lacks room, an entity has both types or none.
*/
static bool fill(doom_t *s, rules_rng_t *r)
{
    uint64_t values[DOOM_ENTITIES][2][2];
    bridge_edit_t edits[2 * DOOM_ENTITIES];
    uint32_t name;
    uint32_t n = 0;

    for (uint32_t i = 0; i < 2 * DOOM_ENTITIES; i++) {
        s->has[i / 2][i % 2] = rules_below(r, 3) >= i % 2 + 1;
        if (s->lacks && i % 2)
            s->has[i / 2][1] = s->has[i / 2][0];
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
    return (!bridge_write(s->w.h.w, doom_module, edits, n));
}

/* An entity goes. It stays as a husk if it has the type that stays. */
static void end(doom_t *s, uint32_t e)
{
    if (s->state[e] != DOOM_ALIVE || (s->lacks && s->has[e][1]))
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
        if (s->lacks || s->state[i / 2] != DOOM_ALIVE || !name
            || s->state[name - 1] != DOOM_DEAD)
            continue;
        end(s, i / 2);
        more = true;
    }
    return (more);
}

/* The world destroys 1 to 3 entities in 1 barrier, and the peer follows. */
static bool destroy(doom_t *s, rules_rng_t *r, rules_try_t *t)
{
    bridge_edit_t edits[3];
    const uint32_t count = 1 + rules_below(r, 3);
    const int64_t since = bridge_read_tick(s->w.h.w);
    uint32_t e;

    for (uint32_t i = 0; i < count; i++) {
        e = rules_below(r, DOOM_ENTITIES);
        edits[i] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[e],
            nullptr };
        end(s, e);
    }
    while (follow(s))
        continue;
    if (!doom_spoil(s, edits, count, t))
        return (false);
    plan_forget();
    if (bridge_write(s->w.h.w, doom_module, edits, count) == 1)
        return (kept_fail(t, "no destroy: %s", plan_heard.error));
    return (doom_judge(s, t) && kept_carry(&s->w, &s->peer, since, t));
}

/*
** A world that lacks room destroys 6 times. An entity that stays with a dead
** name still loses each later name of a field of clear.
*/
static bool try_world(doom_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t rounds = s->lacks ? 6 : 1;
    int64_t since;
    bool ok;

    if (!doom_open(s, r, t) || !kept_carry(&s->w, &s->peer, -1, t))
        return (false);
    since = bridge_read_tick(s->w.h.w);
    if (!fill(s, r))
        return (kept_fail(t, "no values: %s", plan_heard.error));
    ok = kept_carry(&s->w, &s->peer, since, t)
        && kept_carry(&s->w, &s->peer, -1, t);
    for (uint32_t i = 0; ok && i < rounds; i++)
        ok = destroy(s, r, t);
    return (ok);
}

/*
** A barrier ends, whatever the entities name: a cascade goes on until no
** living entity names a dead one in a field of cascade, and a husk stays.
** A field of clear that names a dead entity becomes 0, but the removed value
** of an observer has the name: docs/extern/bridge_abi.h.md, *References* and
** *Removed values*. A peer that takes the delta of the barrier is the same, as
** is one that takes the delta in which each reference is new. A world whose
** tables are all in use gives an image that its peer takes too.
** An entity whose husk finds no table stays, with its fields of clear at 0.
*/
bool rules_doom(rules_try_t *t)
{
    static doom_t s;
    rules_rng_t r = { t->seed ^ 0xe7037ed1a0b428dbull };
    uint32_t husks = 0;
    uint32_t spoilt = 0;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 32; i++) {
        s = (doom_t){ .lacks = i % 4 == 1 };
        ok = try_world(&s, &r, t);
        husks += s.husks;
        spoilt += s.spoilt;
        plan_close(&s.w);
        plan_close(&s.peer);
    }
    if (ok && !spoilt)
        return (kept_fail(t, "no peer took a spoiled image"));
    return (ok && (husks || kept_fail(t, "no entity became a husk")));
}
