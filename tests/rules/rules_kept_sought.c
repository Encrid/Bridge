/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** A module finds types of another one in its phases, and some in init. Two
** worlds run a drawn count of phases each, so they found other types. Then
** the second one takes an image of the first. From then on each find gives
** the same in both, and the sums are the same, also after the module that
** declares the types unloads: docs/extern/bridge_abi.h.md, find. In half of
** the worlds, the module keeps each slot in its persistent memory. It reads a
** column by it from then on, and never asks again. In the other half, it can
** have 1 to 3 slices, and each of them gives a new entity the type pb:N. The
** finds make the lists of the slots longer, and each slice reads them, in a
** later phase or in the same level as the finds. That is also so in the first
** phase after the image, and after a reload of the module. In a late world
** an observer finds, so the image holds a type that waits for a barrier. The
** peer then does not know the types, or asks for them too, or has their slots.
** In 1 of 3 worlds the finds come after the image, and a delta takes them.
** The module can have a grant to write the types. It asks to destroy an entity
** of 1 type in each round: it goes only if the module may write that type and
** has found it. A model of the finds tells which of them go, in each world.
*/
constexpr uint32_t SOUGHT_TYPES = 4;
constexpr uint32_t SOUGHT_ROUNDS = 4;
constexpr uint32_t SOUGHT_WORLDS = 8;

/* So often a module spawns the 64 ids that it holds. */
constexpr uint32_t SOUGHT_CROWDS = 8;

static const char FIRST[] = "pa:one@0.1.0";
static const char SECOND[] = "pb:two@0.1.0";
static const char *const GRANTS[SOUGHT_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3" };

/* The phases before the image, the types found in init, and the 2 changes. */
typedef struct {
    plan_world_t w[2];
    uint32_t runs[2];
    uint32_t early;
    uint32_t types;
    uint32_t goes;
    uint32_t renews;
    bool kept;
    uint32_t split;
    bool near;
    bool late;
    uint32_t peer;
    bool delta;
    bool writes;
    bool knows;
    uint64_t doomed[SOUGHT_ROUNDS];
    bridge_edit_t e;
    uint32_t value;
} sought_t;

static void state(bridge_module_config_t *cfg, void *ud)
{
    (void)ud;
    cfg->persistent = 64;
}

/* The slots that the finds of the last phase give, or UINT32_MAX. */
static uint32_t read_gave(void)
{
    const plan_record_t *k = plan_heard.r;
    uint32_t gave = UINT32_MAX;

    for (uint32_t n = 0; n < plan_heard.count && n < PLAN_HEARD; n++)
        if (!strcmp(k[n].text, "found"))
            gave = k[n].arg[0];
    return (gave);
}

/*
** The first find of a type gives no slot: a type that init found has one, and
** each other type gets it at the next barrier.
*/
static bool judge_first(const sought_t *s, rules_try_t *t)
{
    uint32_t want = 0;

    for (uint32_t k = 0; k < s->types; k++)
        want += s->early >> k & 1;
    return (read_gave() == want || kept_fail(t, "the first finds of %u types "
        "give %u slots, and init found %u", s->types, read_gave(), want));
}

/* An entity of a late world gets the type pb:N, so the observer finds. */
static bool ask_late(sought_t *s, uint32_t i)
{
    bridge_world_t *w = s->w[i].h.w;

    s->e = (bridge_edit_t){ .kind = BRIDGE_EDIT_ATTACH,
        .type = plan_find_type(w, "pb:N"), .value = &s->value };
    return (!bridge_spawn(w, SECOND, &s->e.id, 1)
        && !bridge_write(w, SECOND, &s->e, 1));
}

/* The plan of the module that finds, which a reload of it has too. */
static bool load_second(sought_t *s, uint32_t i, bool reload)
{
    const plan_module_t b = { .identity = SECOND, .file = i ? "planned-four"
        : "planned-two", .reads = GRANTS, .read_count = SOUGHT_TYPES,
        .grants = GRANTS, .grant_count = s->writes ? SOUGHT_TYPES : 0,
        .split = (uint8_t)s->split, .guarded = true, .state = state,
        .failures = BRIDGE_NO_LIMIT,
        .reload = reload };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pb:N { uint32_t v; }");
    for (uint32_t k = 0; k < s->types; k++)
        if (s->early >> k & 1)
            plan_add(&p, "f pa:T%u 0", k);
    plan_add(&p, "g %u pa:T %u %u", s->types, s->kept, s->late ? 2
        : s->split > 0);
    if (s->late)
        plan_add(&p, "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_ATTACH);
    plan_add(&p, "s update 0.1.1 - -");
    if (s->split)
        plan_add(&p, "k %s %u 0.1.1 - 0", s->near ? "update" : "present",
            BRIDGE_RUN_SPLIT);
    return (!plan_load(&s->w[i], &p, &b));
}

static bool open_world(sought_t *s, uint32_t i, rules_try_t *t)
{
    const plan_module_t a = { .identity = FIRST, .file = i ? "planned-three"
        : "planned" };
    plan_t p = {};
    bool ok;

    s->w[i] = (plan_world_t){ .wide = true };
    for (uint32_t k = 0; k < s->types; k++)
        plan_add(&p, "t 1 %u 4 4 pa:T%u { uint32_t v; }", 1 + k % 2, k);
    ok = !plan_open(&s->w[i]) && !plan_load(&s->w[i], &p, &a)
        && load_second(s, i, false);
    plan_forget();
    for (uint32_t k = 0; ok && k < s->runs[i]; k++)
        ok = !bridge_run_phase(s->w[i].h.w, "update")
            && (k || s->late || judge_first(s, t))
            && !bridge_run_phase(s->w[i].h.w, "present");
    if (t->why[0])
        return (false);
    if (ok && i && s->late && s->peer)
        ok = ask_late(s, i) && (s->peer == 1
            || !bridge_run_phase(s->w[i].h.w, "update"));
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

/*
** How many of the types the finds of the next phase give, or false. The slices
** run after them, and no call is refused.
*/
static bool run(sought_t *s, uint32_t i, uint32_t *gave)
{
    plan_forget();
    s->e.type = plan_find_type(s->w[i].h.w, "pb:N");
    if (s->late && bridge_write(s->w[i].h.w, SECOND, &s->e, 1))
        return (false);
    if (bridge_run_phase(s->w[i].h.w, "update")
        || bridge_run_phase(s->w[i].h.w, "present") || plan_heard.error[0])
        return (false);
    *gave = read_gave();
    return (*gave != UINT32_MAX);
}

/*
** A kept slot reads the type that it was given for. Only the types of a table
** have a column to read, and the first row has the value i + 1 of type i.
*/
static bool judge_kept(const sought_t *s, uint32_t round, rules_try_t *t)
{
    const plan_record_t *k = plan_heard.r;
    uint32_t want;

    for (uint32_t n = 0; n < plan_heard.count && n < PLAN_HEARD; n++) {
        if (strcmp(k[n].text, "kept"))
            continue;
        want = k[n].arg[0] % 2 || round >= s->goes ? 0 : k[n].arg[0] + 1;
        if (k[n].arg[1] != want)
            return (kept_fail(t, "%u and %u phases before the image, round "
                "%u: the kept slot of pa:T%u reads %u and not %u", s->runs[0],
                s->runs[1], round, k[n].arg[0], k[n].arg[1], want));
    }
    return (true);
}

/*
** The module asks to destroy the entity of the round, in one world. The barrier
** of a phase with no find decides it, so only the finds before it count. An
** entity that lost its only type with the module pa carries nothing, so it
** goes too: docs/extern/bridge_abi.h.md, *destroy*.
*/
static bool ask_end(const sought_t *s, uint32_t i, uint32_t round,
    rules_try_t *t)
{
    static uint32_t seen[2];
    const bridge_edit_t e = { .kind = BRIDGE_EDIT_DESTROY,
        .id = s->doomed[round] };
    bridge_world_t *w = s->w[i].h.w;
    const bool found = s->knows || s->early >> round % s->types & 1;
    const bool goes = round > s->goes || (s->writes && found);
    int is;

    if (bridge_write(w, SECOND, &e, 1) == 1
        || bridge_run_phase(w, "present"))
        return (false);
    is = bridge_read_value(w, e.id, plan_find_type(w, "pb:N"),
        (bridge_buffer_t){});
    seen[goes]++;
    rules_need("a destroy of what the module may not write", seen[0]);
    rules_need("a destroy that a find allows", seen[1]);
    return ((is == BRIDGE_READ_DEAD) == goes || kept_fail(t, "world %u, round "
        "%u: the destroyed entity reads %d, and the module %s destroy it", i,
        round, is, goes ? "may" : "may not"));
}

static bool judge_round(sought_t *s, uint32_t round, rules_try_t *t)
{
    uint32_t gave[2];
    uint64_t sums[2] = {};
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++)
        ok = ask_end(s, i, round, t)
            && (round != s->renews || load_second(s, i, true))
            && (round != s->goes || !bridge_unload(s->w[i].h.w, FIRST))
            && run(s, i, &gave[i]) && !bridge_checksum(s->w[i].h.w, &sums[i])
            && judge_kept(s, round, t);
    if (t->why[0])
        return (false);
    if (ok && plan_count_said("strange memory", SECOND))
        return (kept_fail(t, "a system sees memory that is not as it "
            "states"));
    if (!ok)
        return (kept_fail(t, "no round: %s", plan_heard.error));
    if (gave[0] != gave[1])
        return (kept_fail(t, "%u and %u phases before the image, round %u: "
            "the finds give %u slots, and %u in the peer", s->runs[0],
            s->runs[1], round, gave[0], gave[1]));
    s->knows = true;
    return (sums[0] == sums[1] || kept_fail(t, "%u and %u phases before the "
        "image: the sums differ after the round %u", s->runs[0], s->runs[1],
        round));
}

/* Gives an entity of the first world each type of the module pa and pb:N. */
static bool fill(sought_t *s, rules_try_t *t)
{
    char name[] = "pa:T0";
    bridge_world_t *w = s->w[0].h.w;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH };
    uint32_t value;
    bool ok = !bridge_spawn(w, SECOND, &e.id, 1);

    for (uint32_t i = 0; ok && i <= s->types; i++) {
        value = i + 1;
        name[4] = (char)('0' + i);
        e.type = plan_find_type(w, i < s->types ? name : "pb:N");
        e.value = &value;
        ok = !bridge_write(w, i < s->types ? FIRST : SECOND, &e, 1);
    }
    s->value = value;
    s->e = e;
    s->e.value = &s->value;
    return (ok || kept_fail(t, "no row: %s", plan_heard.error));
}

/* Gives each round an entity of 1 type, for the destroy of that round. */
static bool fill_doomed(sought_t *s, rules_try_t *t)
{
    char name[] = "pa:T0";
    bridge_world_t *w = s->w[0].h.w;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH };
    bool ok = !bridge_spawn(w, FIRST, s->doomed, SOUGHT_ROUNDS);

    for (uint32_t i = 0; ok && i < SOUGHT_ROUNDS; i++) {
        const uint32_t value = 1 + i % s->types;

        name[4] = (char)('0' + i % s->types);
        e.type = plan_find_type(w, name);
        e.id = s->doomed[i];
        e.value = &value;
        ok = !bridge_write(w, FIRST, &e, 1);
    }
    return (ok || kept_fail(t, "no entity to destroy: %s",
        plan_heard.error));
}

/*
** The peer spawns more entities than the first world ever has, so the image
** that it takes has fewer than its most.
*/
static bool crowd(const sought_t *s, rules_try_t *t)
{
    uint64_t ids[64];

    for (uint32_t i = 0; i < SOUGHT_CROWDS; i++)
        if (bridge_spawn(s->w[1].h.w, FIRST, ids, 64))
            return (kept_fail(t, "no crowd: %s", plan_heard.error));
    return (true);
}

/* The deltas with finds, and those of them over a reload. */
static uint32_t deltas[2];

/*
** The module takes new ids, and then its first world reloads it. The delta
** after that still holds the ids that came before the reload.
*/
static bool renew_first(sought_t *s, rules_rng_t *r, rules_try_t *t)
{
    uint64_t ids[8];
    uint32_t gave;

    if (s->kept || !rules_below(r, 3))
        return (true);
    s->knows = false;
    deltas[1]++;
    return ((!bridge_spawn(s->w[0].h.w, SECOND, ids, 1 + rules_below(r, 8))
        && run(s, 0, &gave) && load_second(s, 0, true)) || kept_fail(t, "no reload for a delta: "
        "%s", plan_heard.error));
}

/* The peer takes an image, and in a delta world the finds after it too. */
static bool carry(sought_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t runs = 1 + rules_below(r, 2);
    uint32_t gave;
    int64_t since;

    if (!crowd(s, t) || !kept_carry(&s->w[0], &s->w[1], -1, t))
        return (false);
    if (!s->delta)
        return (true);
    since = bridge_read_tick(s->w[0].h.w);
    for (uint32_t i = 0; i < runs; i++)
        if (!run(s, 0, &gave))
            return (kept_fail(t, "no phase for a delta: %s",
                plan_heard.error));
    s->knows = true;
    deltas[0]++;
    return (renew_first(s, r, t) && kept_carry(&s->w[0], &s->w[1], since, t));
}

/*
** The first world of each seed has a find that makes the lists longer in the
** level of the slices. In the second one, only the peer found types before the
** image, so its module may not destroy what it could before. In the third one,
** the observer finds a type in the last call before the image, and it had no
** slot of it.
*/
static bool try_world(sought_t *s, uint32_t world, rules_rng_t *r, rules_try_t *t)
{
    bool ok = true;

    s->types = 1 + rules_below(r, SOUGHT_TYPES);
    s->early = rules_below(r, 1u << SOUGHT_TYPES)
        & rules_below(r, 1u << SOUGHT_TYPES);
    s->kept = rules_below(r, 2);
    s->late = !rules_below(r, 4);
    s->peer = rules_below(r, 3);
    s->kept = s->kept && !s->late;
    s->split = s->kept || s->late ? 0 : rules_below(r, 4);
    s->near = rules_below(r, 2);
    if (!world) {
        s->kept = s->late = false;
        s->near = true;
        s->split = 2 + rules_below(r, 2);
        s->early &= ~1u;
    }
    s->delta = !rules_below(r, 3);
    s->writes = rules_below(r, 2);
    s->goes = rules_below(r, 2 * SOUGHT_ROUNDS);
    s->renews = s->kept ? UINT32_MAX : rules_below(r, 2 * SOUGHT_ROUNDS);
    for (uint32_t i = 0; i < 2; i++)
        s->runs[i] = rules_below(r, 3);
    if (world == 1) {
        s->early = 0;
        s->late = s->delta = false;
        s->writes = true;
        s->runs[0] = 0;
        s->runs[1] = 1 + rules_below(r, 2);
    }
    if (world == 2) {
        s->early &= ~1u;
        s->kept = s->delta = false;
        s->late = true;
        s->split = s->runs[0] = 0;
        s->goes = 1 + s->goes % SOUGHT_ROUNDS;
        s->renews = 1 + s->renews % SOUGHT_ROUNDS;
    }
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = open_world(s, i, t);
    s->knows = s->runs[0] && !s->late;
    ok = ok && fill_doomed(s, t) && fill(s, t) && carry(s, r, t);
    for (uint32_t k = 0; ok && k < SOUGHT_ROUNDS; k++)
        ok = judge_round(s, k, t);
    for (uint32_t i = 0; i < 2; i++)
        plan_close(&s->w[i]);
    return (ok);
}

bool rules_sought(rules_try_t *t)
{
    static sought_t s;
    rules_rng_t r = { t->seed ^ 0x3c6ef372fe94f82bull };
    bool ok = true;

    for (uint32_t i = 0; ok && i < SOUGHT_WORLDS; i++) {
        s = (sought_t){};
        ok = try_world(&s, i, &r, t) && rules_kept_orphan(i, t)
            && rules_kept_alone((uint32_t)t->seed * SOUGHT_WORLDS + i, t)
            && rules_kept_synced((uint32_t)t->seed * SOUGHT_WORLDS + i, t);
    }
    rules_need("finds in a delta", deltas[0]);
    rules_need("a delta over a reload", deltas[1]);
    return (ok);
}
