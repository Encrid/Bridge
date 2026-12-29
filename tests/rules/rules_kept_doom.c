/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept_doom.h"

const char doom_module[] = "pa:one@0.1.0";

/*
** Attaches values that name random entities, and some that name none. In a
** world that lacks room, an entity with type 1 has type 0 too.
*/
static bool fill(doom_t *s, rules_rng_t *r)
{
    uint64_t values[DOOM_ENTITIES][DOOM_TYPES][2];
    bridge_edit_t edits[DOOM_TYPES * DOOM_ENTITIES];
    uint32_t name;
    uint32_t e;
    uint32_t k;
    uint32_t n = 0;

    for (uint32_t i = 0; i < DOOM_TYPES * DOOM_ENTITIES; i++) {
        e = i / DOOM_TYPES;
        k = i % DOOM_TYPES;
        s->has[e][k] = k == 1 && s->lacks ? s->has[e][0]
            && rules_below(r, 4) : rules_below(r, 3) >= 1 + (k != 0);
        if (!s->has[e][k])
            continue;
        for (uint32_t f = 0; f < 2; f++) {
            name = rules_below(r, 4) ? 1 + rules_below(r, DOOM_ENTITIES) : 0;
            s->names[e][k][f] = name;
            values[e][k][f] = name ? s->ids[name - 1] : 0;
        }
        edits[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, s->types[k],
            s->ids[e], values[e][k] };
    }
    return (!bridge_write(s->w.h.w, doom_module, edits, n));
}

/* Whether an entity goes. It is a husk then if it has the type that stays. */
static bool end(doom_t *s, uint32_t e)
{
    if (s->state[e] != DOOM_ALIVE || (s->fillers[0] && s->has[e][1]))
        return (false);
    s->state[e] = s->has[e][1] ? DOOM_HUSK : DOOM_DEAD;
    s->husks += s->has[e][1];
    return (true);
}

/* Each living entity whose field of cascade names a dead one goes, in turn. */
static bool follow(doom_t *s)
{
    uint32_t name;
    bool more = false;

    for (uint32_t i = 0; i < DOOM_TYPES * DOOM_ENTITIES; i++) {
        const uint32_t e = i / DOOM_TYPES;

        name = s->has[e][i % DOOM_TYPES] ? s->names[e][i % DOOM_TYPES][1] : 0;
        more |= name && s->state[name - 1] == DOOM_DEAD && end(s, e);
    }
    return (more);
}

/*
** The entities that a barrier destroys as a table goes free: living ones of
** type 2 or of no type, which need no room. Holders that waited name some.
*/
static uint32_t end_plain(doom_t *s, rules_rng_t *r, bridge_edit_t *edits)
{
    uint32_t n = 0;

    for (uint32_t e = 0; e < DOOM_ENTITIES; e++) {
        if (s->has[e][1] || !rules_below(r, 4) || !end(s, e))
            continue;
        edits[n++] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[e],
            nullptr };
    }
    return (n);
}

/* The entities that are told with a name that died in the same barrier. */
static uint32_t count_ended(const doom_t *s)
{
    uint32_t n = 0;

    for (uint32_t e = 0; e < DOOM_ENTITIES; e++) {
        const uint32_t name = s->names[e][0][0];

        n += s->has[e][0] && s->before[e] == DOOM_ALIVE
            && s->state[e] == DOOM_HUSK && name
            && s->state[name - 1] == DOOM_DEAD
            && s->before[name - 1] == DOOM_ALIVE;
    }
    return (n);
}

/*
** A table goes free. Then each entity that stayed with a dead name becomes a
** husk at that barrier: docs/extern/bridge_abi.h.md, *References*. An observer
** hears of it once, with the names that die in that barrier. The peer has an image of the world from before. It gets the
** same edit then, and is the same.
*/
static bool give_table(doom_t *s, rules_rng_t *r, uint32_t *left,
    rules_try_t *t)
{
    bridge_edit_t gone[1 + DOOM_ENTITIES] = { { .kind = BRIDGE_EDIT_DESTROY,
        .id = s->fillers[0] } };
    const uint32_t husks = s->husks;
    rules_bytes_t b[2];
    uint32_t n;
    bool ok;

    memcpy(s->before, s->state, sizeof(s->before));
    memset(s->change, 0, sizeof(s->change));
    s->fillers[0] = 0;
    n = 1 + end_plain(s, r, gone + 1);
    if (!kept_carry(&s->w, &s->peer, -1, t) || bridge_write(s->peer.h.w,
        doom_module, gone, n))
        return (kept_fail(t, "no table goes free: %s", plan_heard.error));
    while (follow(s))
        continue;
    *left += s->husks - husks;
    s->ended = count_ended(s);
    plan_forget();
    if (bridge_write(s->w.h.w, doom_module, gone, n))
        return (kept_fail(t, "no table goes free: %s", plan_heard.error));
    b[0] = rules_take(s->w.h.w, -1);
    b[1] = rules_take(s->peer.h.w, -1);
    ok = doom_judge(s, t) && rules_same(b[0], b[1], t, "a peer that took an "
        "image with an entity that stays");
    free(b[0].at);
    free(b[1].at);
    return (ok);
}

/*
** The world tells how many of the destroys left their entity as it was, for
** want of a table, and names no other budget. A second destroy of that entity
** in the barrier is no change that it lost.
*/
static bool judge_left(const doom_t *s, const bridge_edit_t *edits,
    uint32_t count, rules_try_t *t)
{
    static const char START[] = "Not applied, of the changes it asked: ";
    uint32_t want = 0;
    uint32_t told = 0;
    const char *at;

    for (uint32_t i = 0; s->lacks && i < count; i++) {
        uint32_t e = 0;
        uint32_t k = 0;

        while (s->ids[e] != edits[i].id)
            e++;
        while (edits[k].id != edits[i].id)
            k++;
        want += k == i && s->has[e][1]
            && edits[i].kind == BRIDGE_EDIT_DESTROY;
    }
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        at = strstr(plan_heard.r[i].text, START);
        told += at && strstr(plan_heard.r[i].text, "[budget] tables of")
            ? (uint32_t)strtoul(at + strlen(START), nullptr, 10) : 0;
    }
    return (told == want || kept_fail(t, "the world tells of %u changes that "
        "it left, and the rule of %u: %s", told, want, plan_heard.error));
}

/* Gives a type of an entity a value with 2 names, or takes the type away. */
static bridge_edit_t give(doom_t *s, rules_rng_t *r, uint32_t e, uint32_t k,
    bool takes)
{
    static uint64_t values[DOOM_ENTITIES][DOOM_TYPES][2];
    uint64_t *value = values[e][k];

    s->has[e][k] = !takes;
    for (uint32_t f = 0; !takes && f < 2; f++) {
        s->names[e][k][f] = rules_below(r, DOOM_ENTITIES + 1);
        value[f] = s->names[e][k][f] ? s->ids[s->names[e][k][f] - 1] : 0;
    }
    return ((bridge_edit_t){ takes ? BRIDGE_EDIT_DETACH : BRIDGE_EDIT_ATTACH,
        s->types[k], s->ids[e], takes ? nullptr : value });
}

/*
** In a world with room, half of the barriers change living entities beside the
** destroys. Type 0 can get a value or go, and type 2 can get a value. A cascade
** of the same barrier can take such an entity.
** In a world that lacks room, a barrier can take type 1 of an entity. So a holder
** that waits needs no room any more, and goes with what depends on it.
*/
static uint32_t change(doom_t *s, rules_rng_t *r, bridge_edit_t *edits,
    uint32_t count)
{
    const bool changes = rules_below(r, 2);
    uint32_t n = count;

    for (uint32_t e = 0; e < DOOM_ENTITIES; e++) {
        enum doom_change how = changes && !rules_below(r, 3)
            ? s->lacks ? DOOM_LOOSENS : (enum doom_change)rules_below(r, 6)
            : DOOM_NONE;

        for (uint32_t i = 0; i < count; i++)
            how = edits[i].id == s->ids[e] ? DOOM_NONE : how;
        if (s->state[e] != DOOM_ALIVE || (how >= DOOM_TAKES && !s->has[e][0])
            || (how == DOOM_LOOSENS && !(s->has[e][0] && s->has[e][1])))
            how = DOOM_NONE;
        s->change[e] = how;
        if (how == DOOM_GIVES || how >= DOOM_TAKES)
            edits[n++] = give(s, r, e, 0, how >= DOOM_TAKES);
        if (how == DOOM_LOOSENS)
            edits[n++] = give(s, r, e, 1, true);
        if (how == DOOM_GIVES_OTHER || how == DOOM_SWAPS)
            edits[n++] = give(s, r, e, 2, false);
    }
    return (n);
}

/* The changed entities that the barrier tells with a name that dies in it. */
static void count_told(doom_t *s)
{
    for (uint32_t e = 0; e < DOOM_ENTITIES; e++) {
        const uint32_t name = s->names[e][0][0];
        const bool dies = s->change[e] != DOOM_NONE && name
            && s->state[name - 1] == DOOM_DEAD
            && s->before[name - 1] != DOOM_DEAD;

        s->loose += s->change[e] == DOOM_LOOSENS && s->state[e] == DOOM_DEAD;
        s->told += dies && s->has[e][0] && s->state[e] != DOOM_ALIVE;
        s->taken += dies && s->change[e] >= DOOM_TAKES
            && s->state[e] == DOOM_ALIVE;
    }
}

/*
** The world destroys 1 to 3 entities in 1 barrier. The peer follows then, or
** after more of these barriers: a holder that went is then no holder in them.
*/
static bool destroy(doom_t *s, rules_rng_t *r, rules_try_t *t)
{
    bridge_edit_t edits[3 + 2 * DOOM_ENTITIES];
    uint32_t count = 1 + rules_below(r, 3);
    const int64_t since = bridge_read_tick(s->w.h.w);
    uint32_t e;

    if (!s->lags && !doom_spoil(s, t))
        return (false);
    memcpy(s->before, s->state, sizeof(s->before));
    for (uint32_t i = 0; i < count; i++) {
        e = rules_below(r, DOOM_ENTITIES);
        edits[i] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->ids[e],
            nullptr };
        (void)end(s, e);
    }
    count = change(s, r, edits, count);
    while (follow(s))
        continue;
    count_told(s);
    plan_forget();
    if (bridge_write(s->w.h.w, doom_module, edits, count) == 1)
        return (kept_fail(t, "no destroy: %s", plan_heard.error));
    return (judge_left(s, edits, count, t) && doom_judge(s, t)
        && (s->lags || kept_carry(&s->w, &s->peer, since, t)));
}

/*
** A world that lacks room, or whose peer lags, destroys 6 times. An entity that
** stays with a dead name still loses each later name of a field of clear.
*/
static bool try_world(doom_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t rounds = s->lacks || s->lags ? 6 : 1;
    int64_t since;
    bool ok;

    if (!doom_open(s, r, t) || !kept_carry(&s->w, &s->peer, -1, t))
        return (false);
    since = bridge_read_tick(s->w.h.w);
    if (!fill(s, r))
        return (kept_fail(t, "no values: %s", plan_heard.error));
    ok = kept_carry(&s->w, &s->peer, since, t)
        && doom_keep(s, t) && kept_carry(&s->w, &s->peer, -1, t);
    since = bridge_read_tick(s->w.h.w);
    for (uint32_t i = 0; ok && i < rounds; i++)
        ok = destroy(s, r, t);
    return (ok && (!s->lags || kept_carry(&s->w, &s->peer, since, t)));
}

/*
** A barrier ends, whatever the entities name: a cascade goes on until no
** living entity names a dead one in a field of cascade, and a husk stays.
** A field of clear that names a dead entity becomes 0, but the removed value
** of an observer has the name: docs/extern/bridge_abi.h.md, *References* and
** *Removed values*. A peer that takes the delta of the barrier is the same, as
** is one that takes the delta in which each reference is new. A world whose
** tables are all in use gives an image that its peer takes too.
** An entity whose husk finds no table stays, with its fields of clear at 0. It
** goes at the barrier that frees a table, or in the reload that frees one.
*/
bool rules_doom(rules_try_t *t)
{
    static doom_t s;
    rules_rng_t r = { t->seed ^ 0xe7037ed1a0b428dbull };
    static uint32_t late;
    static uint32_t left;
    static uint32_t doomed;
    static uint32_t told[4];
    static uint32_t early;
    uint32_t husks = 0;
    uint32_t spoilt = 0;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 32; i++) {
        s = (doom_t){ .lacks = i % 4 == 1, .lags = i % 8 < 2 };
        ok = try_world(&s, &r, t) && (!s.lacks || ((!s.lags
            || give_table(&s, &r, &left, t))
            && doom_reload(&s, s.lags, &late, t)));
        husks += s.husks;
        spoilt += s.spoilt;
        told[0] += s.told;
        told[1] += s.taken;
        told[2] += s.ended;
        told[3] += s.loose;
        plan_close(&s.w);
        plan_close(&s.peer);
    }
    for (uint32_t i = 0; ok && i < 32; i++)
        ok = doom_unload(&r, &doomed, t);
    for (uint32_t i = 0; ok && i < 48; i++)
        ok = doom_past(&r, &early, t);
    rules_need("an entity that a reload makes a husk", late);
    rules_need("an entity that stays until a table goes free", left);
    rules_need("a changed entity that a cascade tells with a name that dies",
        told[0]);
    rules_need("a component that goes off a living entity as its name dies",
        told[1]);
    rules_need("a name that dies as its holder finds a table at last",
        told[2]);
    rules_need("a holder that goes as it loses the component that it keeps",
        told[3]);
    rules_need("an id that a holder names before a spawn gives it, and that "
        "ends while the holder waits", early);
    rules_need("an entity that goes by the unload of another module", doomed);
    if (ok && !spoilt)
        return (kept_fail(t, "no image was spoiled"));
    return (ok && (husks || kept_fail(t, "no entity became a husk")));
}
