/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>

#include "../modules/played.h"
#include "rules_olds.h"

/*
** A refused reload leaves the use of the persistent arena as it was, so any number
** of them does. Only the bytes that the shutdown of an old instance took stay, and
** with them those that the refused instance took before it.
**
** A world runs rounds of a reload that is refused and one that is taken. Each
** instance takes words, and so does each shutdown. The last reload takes the rest
** of the share, to the word, and the next word is refused. In some groups, the last
** reload that is refused gives the first module a second range. Its instance takes
** the rest of the first range, so the shutdown takes words of the second one, or
** all of them.
**
** Each instance also makes entities when it starts, and in its shutdown. Those of
** an instance that is refused are none. Those of the shutdown of an old instance
** stay, also if the reload fails after it, and no later one gets their ids.
**
** The refused reload makes pa:One a singleton, and that has 1 carrier. The shutdown
** gives it the second one, or an early one is there before the reload.
**
** A new instance can have slices, whose blocks hold ids of their own, and fewer
** spawns than the old one. The shutdown names ids after those in use, which can be
** of such a block, also of another member of the group, of the block that goes back
** to the old instance, or of none. A model tells which name stays and which holder
** goes: docs/extern/bridge_abi.h.md, *References*. The world takes its own image
** after each reload. In half of the worlds, a range has the ids of the first
** module.
**
** The refused reload moves pa:Tie to another storage. The new instance still finds
** the holder of an entity. The other member may not clone a carrier.
*/
constexpr uint32_t SHARE_WORDS = 256;
constexpr uint32_t SHARE_ROUNDS = 4;
constexpr uint32_t SHARE_IDS = 256;
constexpr uint32_t SHARE_SPAWNS = 8;
constexpr uint32_t SHARE_NEAR = 8;
constexpr uint32_t SHARE_TIES = 5;
constexpr uint32_t SHARE_FIRST = 200;
constexpr uint32_t SHARE_HELD = 1024;
constexpr uint32_t SHARE_SECTION = 8;
constexpr uint32_t SHARE_BLOCKS = 8;

/*
** The ids that the modules and their workers hold for a later spawn. The place 0 is
** of a module, and the others are of its workers. An id has a turn in its block, and
** each block has a count, in the order of the modules.
*/
typedef struct {
    uint64_t id[SHARE_HELD];
    uint32_t place[SHARE_HELD];
    uint32_t turn[SHARE_HELD];
    uint32_t count;
    uint32_t counts[SHARE_BLOCKS];
} share_held_t;

/* An entity with pa:Tie, whose 3 fields clear, cascade and keep. */
typedef struct {
    uint64_t id;
    uint64_t name[3];
    bool lives;
} share_tie_t;

/*
** The instance of the first module that runs: its plan, and the entities that it
** can name in its shutdown, which are those of its plan and those that it made.
*/
typedef struct {
    uint64_t made[PLAYED_MADE];
    uint32_t count;
    uint64_t ties[SHARE_TIES];
    uint32_t seed;
    uint32_t split;
    uint32_t spawns;
    bool writes;
} share_own_t;

enum share_end : uint32_t { SHARE_STAYS, SHARE_FAILED, SHARE_TAKEN };

typedef struct {
    plan_world_t w;
    uint32_t modules;
    uint32_t used[2];
    uint32_t ends[2];
    uint32_t share;
    uint64_t id[2];
    uint32_t makes[2];
    uint64_t ties[SHARE_TIES];
    uint32_t after;
    uint32_t near;
    uint32_t split;
    uint32_t spawns;
    bool bare;
    uint32_t seed;
    uint32_t last;
    uint64_t made[SHARE_IDS];
    uint32_t count;
    bool alive;
    bool turned;
    bool clones;
    bool grows;
    bool ranged;
    share_own_t own;
    share_tie_t tie[SHARE_TIES];
    share_held_t held[2];
    uint32_t seen;
    uint32_t kept;
    uint32_t went;
    uint32_t news;
    bool twice;
} share_t;

static void set_share(bridge_module_config_t *cfg, void *ud)
{
    cfg->persistent = 8ll * *(const uint32_t *)ud;
}

/* Each share has the room to grow. */
static void set_world(host_t *h, void *ud)
{
    static const bridge_range_t RANGE = { "pa:one", SHARE_FIRST, 300 };

    h->cfg.budget.persistent = 32 * SHARE_WORDS;
    if (!*(const bool *)ud)
        return;
    h->cfg.ranges = &RANGE;
    h->cfg.range_count = 1;
}

/* The entities that the shutdown can name, and what it ties to them. */
static void add_ties(const share_t *x, plan_t *p)
{
    char ids[PLAN_LINE];
    char calls[PLAN_LINE];
    size_t at = (size_t)snprintf(ids, sizeof(ids), "i %u,%u",
        (uint32_t)(x->id[1] >> 32), (uint32_t)x->id[1]);
    size_t used = (size_t)snprintf(calls, sizeof(calls), "c 7 1 %u,1,0,1",
        PLAYED_ATTACH);

    for (uint32_t k = 0; k < SHARE_TIES; k++) {
        at += (size_t)snprintf(ids + at, sizeof(ids) - at, ",%u,%u",
            (uint32_t)(x->ties[k] >> 32), (uint32_t)x->ties[k]);
        used += (size_t)snprintf(calls + used, sizeof(calls) - used,
            ",%u,%u,1,%u", PLAYED_ATTACH, 2 + k, x->seed + k);
    }
    for (uint32_t k = 0; k < SHARE_NEAR; k++)
        at += (size_t)snprintf(ids + at, sizeof(ids) - at, ",%u,%u",
            1 + (x->seed + k) % 3, x->after + k * x->near);
    plan_add(p, "%s", ids);
    plan_add(p, "%s", calls);
}

/* An id that lives is of 1 entity only. */
static bool note_id(share_t *x, uint64_t id)
{
    uint32_t i = 0;

    while (i < x->count && x->made[i] != id)
        i++;
    if (i < x->count || i == SHARE_IDS)
        return (false);
    x->made[x->count++] = id;
    return (true);
}

/* Notes what the observer of the first module made since the last time. */
static void follow(share_t *x)
{
    for (; x->seen < plan_heard.count; x->seen++) {
        const plan_record_t *k = &plan_heard.r[x->seen];
        const uint64_t id = (uint64_t)k->arg[0] << 32 | k->arg[1];

        if (strcmp(k->text, "made") || strcmp(k->identity, plan_who[0])
            || x->own.count == PLAYED_MADE)
            continue;
        x->own.made[x->own.count++] = id;
        x->twice = !note_id(x, id) || x->twice;
    }
}

static void forget(share_t *x)
{
    follow(x);
    plan_forget();
    x->seen = 0;
}

/*
** The instance that starts has the ids of its plan, and then those of its init. The
** records of the shutdown of the old one come first, also if it runs later: the end
** of a shutdown says its lines at once, and those of an init wait for the barrier.
*/
static void own(share_t *x, uint32_t step)
{
    uint32_t olds = x->alive * x->last;

    x->own = (share_own_t){ .count = 1, .seed = x->seed,
        .split = x->split ? x->split : 1, .spawns = x->spawns,
        .writes = step != 0 };
    memcpy(x->own.ties, x->ties, sizeof(x->ties));
    if (step) {
        x->own.made[x->own.count++] = x->id[1];
        for (uint32_t k = 0; k < SHARE_TIES; k++)
            x->own.made[x->own.count++] = x->ties[k];
        for (uint32_t k = 0; k < SHARE_NEAR; k++)
            x->own.made[x->own.count++] = (uint64_t)(1 + (x->seed + k) % 3)
                << 32 | (x->after + k * x->near);
    }
    for (uint32_t h = 0; h < plan_heard.count; h++) {
        const plan_record_t *k = &plan_heard.r[h];

        if (strcmp(k->text, "made") || strcmp(k->identity, plan_who[0])
            || (olds && olds--))
            continue;
        x->own.made[x->own.count++] = (uint64_t)k->arg[0] << 32 | k->arg[1];
    }
    x->seen = plan_heard.count;
}

/*
** The instance takes words when it starts, and more words in its shutdown. It is of
** another file than the loaded one, as 2 instances of a file share the plan.
*/
static int act(share_t *x, const uint32_t *takes, const uint32_t *ends,
    uint32_t share, uint32_t step)
{
    static const uint32_t LEAST = SHARE_WORDS;
    static plan_t p[2];
    plan_module_t m[2];

    for (uint32_t i = 0; i < x->modules; i++) {
        p[i] = (plan_t){};
        m[i] = plan_pair(i, x->turned);
        m[i].reload = step;
        m[i].spawns = i && x->bare ? BRIDGE_NONE : x->spawns;
        m[i].split = (uint8_t)x->split;
        m[i].state = set_share;
        m[i].ud = (void *)(uintptr_t)(i ? &LEAST : &share);
        if (!i)
            plan_add(&p[i], "t 129 %u 4 4 pa:One { uint32_t a; }",
                (uint32_t)(step % 2 ? BRIDGE_SINGLETON : BRIDGE_TABLE));
        if (!i)
            plan_add(&p[i], "t 385 %u 24 8 pa:Tie %s", (uint32_t)(step % 2
                ? BRIDGE_SPARSE_SET : BRIDGE_TABLE), PLAYED[3].desc);
        if (step % 2 && i <= x->clones)
            plan_add(&p[i], "i %u,%u", (uint32_t)(x->id[i] >> 32),
                (uint32_t)x->id[i]);
        if (step % 2 && !i)
            plan_add(&p[i], "c 6 1 %u,1,1,0", PLAYED_HOLDERS);
        if (x->clones && i)
            plan_add(&p[i], "c 6 1 %u,1,1,0", PLAYED_CLONE);
        plan_add(&p[i], "s update - - -");
        plan_add(&p[i], "a %u %s", (uint32_t)BRIDGE_RUN_SPLIT, i ? "-" : "0");
        for (uint32_t k = 1; !i && step % 2 == 0 && k <= SHARE_ROUNDS; k++)
            plan_add(&p[i], "c 2 %u %u,0,0,0", k, PLAYED_SPAWN);
        if (!i && step % 2 == 0)
            plan_add(&p[i], "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_ATTACH);
        if (takes[i])
            plan_add(&p[i], "m %u 0", 8 * takes[i]);
        if (ends[i])
            plan_add(&p[i], "h 1 0 %u", ends[i]);
        for (uint32_t k = 0; k < (i && x->bare ? 0 : x->makes[0]
            + x->makes[1]); k++)
            plan_add(&p[i], "c %u 1 %u,0,0,0", 6 + (k >= x->makes[0]),
                PLAYED_SPAWN);
        if (!i && step && step % 2 == 0)
            add_ties(x, &p[i]);
    }
    forget(x);
    if (step)
        return (plan_reload(&x->w, p, m, x->modules));
    for (uint32_t i = 0; i < x->modules; i++)
        if (plan_load(&x->w, &p[i], &m[i]))
            return (1);
    return (0);
}

/* The second entity names the first one in pa:Tie. */
static bool tie(const share_t *x)
{
    const uint64_t value[3] = { x->id[0] };

    return (!bridge_write(x->w.h.w, plan_who[0], &(bridge_edit_t){
        BRIDGE_EDIT_ATTACH, plan_find_type(x->w.h.w, "pa:Tie"), x->id[1],
        value }, 1) && !bridge_run_phase(x->w.h.w, "update"));
}

/*
** The new instance finds the holder while the rows are still of the old type. It
** says how many it finds, and a sum of their ids.
*/
static bool judge_holder(const share_t *x, rules_try_t *t)
{
    const uint32_t sum = (uint32_t)x->id[1] * 0x9e3779b1u;
    uint32_t i = 0;

    while (i < plan_heard.count && strcmp(plan_heard.r[i].text, "holders"))
        i++;
    if (i == plan_heard.count)
        return (kept_fail(t, "a new instance says no holders"));
    return ((plan_heard.r[i].arg[0] == 1 && plan_heard.r[i].arg[1] == sum)
        || kept_fail(t, "an entity has %u holders of the sum %u in a reload "
        "that moves their type, and not 1 of %u", plan_heard.r[i].arg[0],
        plan_heard.r[i].arg[1], sum));
}

/* The world takes its own image, and is the same after it. */
static bool judge_image(const share_t *x, uint32_t step, rules_try_t *t)
{
    const rules_bytes_t was = rules_take(x->w.h.w, -1);
    const bool ok = was.at && !bridge_apply_image(x->w.h.w, was.at,
        (uint64_t)was.len);

    free(was.at);
    return (ok || kept_fail(t, "step %u: the world refuses its own image: %s",
        step, plan_heard.error));
}

static bool is_dead(const share_t *x, uint64_t id)
{
    return (!id || bridge_read_value(x->w.h.w, id, plan_find_type(x->w.h.w,
        "pa:One"), (bridge_buffer_t){}) == BRIDGE_READ_DEAD);
}

/*
** The ids that each module and each of its workers has for its next spawns, by the
** image: docs/intern/storage/storage_image_modules.c.md. No change waits now. A
** module that fills the world can come first, and it has no worker.
*/
static bool read_held(const share_t *x, uint32_t split, share_held_t *h)
{
    const rules_bytes_t b = rules_take(x->w.h.w, -1);
    rules_read_t r = rules_open_section(b, SHARE_SECTION);
    uint32_t v[2] = {};
    uint32_t i = 0;
    bool ok = r.left != 0;

    *h = (share_held_t){};
    for (; ok && r.left; i++) {
        (void)rules_read(&r, 24);
        (void)rules_read_words(&r, v);
        for (uint32_t k = 0; !r.past && k < v[0]; k++) {
            const void *at = rules_read(&r, sizeof(*h->id));

            if (!at || k < v[1] || h->count == SHARE_HELD)
                continue;
            memcpy(&h->id[h->count], at, sizeof(*h->id));
            h->turn[h->count] = k - v[1];
            h->place[h->count++] = i;
        }
        ok = rules_read_words(&r, v) && !v[0] && !v[1] && !r.past;
    }
    free(b.at);
    i -= x->modules * split;
    if (!ok || i > 1 || h->count == SHARE_HELD)
        return (false);
    for (uint32_t k = 0; k < h->count; k++) {
        h->counts[(h->place[k] - i) % SHARE_BLOCKS]++;
        h->place[k] = (h->place[k] - i) % split;
    }
    return (true);
}

static uint32_t find_held(const share_held_t *h, uint64_t id)
{
    uint32_t i = 0;

    while (i < h->count && h->id[i] != id)
        i++;
    return (i);
}

/*
** Whether an id names something after a reload. An entity lives, and a holder of
** the model lives by the model. An id that no entity has must be of a block. A
** failed reload leaves each block of before. One that is taken gives back those of
** the old workers, and of the old module those over the new spawns, after what the
** shutdown and the new instance took. An id of a new worker is held from its start
** on, so a shutdown can name it too. The image after the reload tells these ids, so
** they come from src: no page states which ones a worker gets. A holder of an
** earlier round is in no list here, as a later reload can end it too.
*/
static bool is_named(const share_t *x, enum share_end end, uint64_t id)
{
    const uint32_t was = find_held(&x->held[0], id);
    const uint32_t now = find_held(&x->held[1], id);
    const uint32_t took = x->alive * x->last + x->makes[0];

    for (uint32_t k = 0; k < SHARE_TIES; k++)
        if (id && x->tie[k].id == id)
            return (x->tie[k].lives);
    if (!id || !is_dead(x, id))
        return (true);
    if (end == SHARE_FAILED)
        return (was < x->held[0].count);
    if (was < x->held[0].count)
        return (!x->held[0].place[was]
            && x->held[0].turn[was] < took + x->spawns);
    return (now < x->held[1].count && x->held[1].place[now]);
}

/*
** What the shutdown writes, and then what a name of no entity does to it. It first
** made entities of its own, whose records are the first ones of the reload.
*/
static void expect_ties(share_t *x, enum share_end end)
{
    const uint32_t before = x->own.count;
    bool again = true;
    uint8_t value[PLAYED_SIZE];

    for (uint32_t h = 0, n = 0; x->alive && h < plan_heard.count
        && n < x->last; h++) {
        const plan_record_t *k = &plan_heard.r[h];

        if (strcmp(k->text, "made") || strcmp(k->identity, plan_who[0]))
            continue;
        x->own.made[x->own.count++] = (uint64_t)k->arg[0] << 32 | k->arg[1];
        n++;
    }
    for (uint32_t k = 0; x->alive && x->own.writes && k < SHARE_TIES; k++) {
        played_fill(value, &PLAYED[3], x->own.seed + k, x->own.made,
            x->own.count);
        x->tie[k] = (share_tie_t){ .id = x->own.ties[k], .lives = true };
        memcpy(x->tie[k].name, value, sizeof(x->tie[k].name));
        for (uint32_t i = 0; i < 2; i++)
            for (uint32_t n = before; n < x->own.count; n++)
                x->news += x->tie[k].name[i] == x->own.made[n];
    }
    while (again) {
        again = false;
        for (uint32_t k = 0; k < SHARE_TIES; k++) {
            share_tie_t *e = &x->tie[k];

            if (!e->lives || is_named(x, end, e->name[1]))
                continue;
            e->lives = false;
            again = true;
            x->went++;
        }
    }
    for (uint32_t k = 0; k < SHARE_TIES; k++) {
        share_tie_t *e = &x->tie[k];

        if (e->lives && !is_named(x, end, e->name[0]))
            e->name[0] = 0;
        for (uint32_t i = 0; i < 2; i++)
            x->kept += e->lives && end == SHARE_FAILED && e->name[i]
                && is_dead(x, e->name[i]);
    }
}

/*
** After a reload that is taken, each module and each of its workers has the ids of
** its spawns, and a module that spawns nothing has none.
*/
static bool judge_blocks(const share_t *x, uint32_t split, uint32_t step,
    rules_try_t *t)
{
    for (uint32_t i = 0; i < x->modules * split; i++) {
        const uint32_t want = i >= split && x->bare ? 0 : x->spawns;

        if (x->held[1].counts[i] != want)
            return (kept_fail(t, "step %u: worker %u of module %u has %u ids "
                "to hand out, and not %u", step, i % split, i / split,
                x->held[1].counts[i], want));
    }
    return (true);
}

/* Each holder of the last shutdown lives and names what the model says. */
static bool judge_names(share_t *x, enum share_end end, uint32_t step,
    rules_try_t *t)
{
    const uint32_t type = plan_find_type(x->w.h.w, "pa:Tie");
    const uint32_t split = end == SHARE_TAKEN && x->split ? x->split
        : x->own.split;

    if (!read_held(x, split, &x->held[1]))
        return (kept_fail(t, "step %u: no ids in the image", step));
    if (end == SHARE_TAKEN && !judge_blocks(x, split, step, t))
        return (false);
    if (end != SHARE_STAYS)
        expect_ties(x, end);
    for (uint32_t k = 0; k < SHARE_TIES; k++) {
        const share_tie_t *e = &x->tie[k];
        uint64_t is[3] = {};
        const int got = !e->id ? 1 : bridge_read_value(x->w.h.w, e->id, type,
            (bridge_buffer_t){ is, sizeof(is) });

        if (got != (e->id && !e->lives ? BRIDGE_READ_DEAD : 1)
            || (e->lives && memcmp(is, e->name, sizeof(is))))
            return (kept_fail(t, "step %u: holder %u gives %d with %llx %llx "
                "%llx, and the model %s with %llx %llx %llx", step, k, got,
                (unsigned long long)is[0], (unsigned long long)is[1],
                (unsigned long long)is[2], e->lives ? "lives" : "goes",
                (unsigned long long)e->name[0], (unsigned long long)e->name[1],
                (unsigned long long)e->name[2]));
    }
    return (true);
}

/* A member of the group asks for a copy of what it may not write. */
static bool refuse_clone(share_t *x, rules_try_t *t)
{
    static const uint32_t NONE[2] = {};

    if (x->modules < 2 || x->bare)
        return (true);
    x->clones = true;
    if (!read_held(x, x->own.split, &x->held[0]))
        return (kept_fail(t, "no ids in the image"));
    if (!act(x, NONE, NONE, SHARE_WORDS, 3)
        || !strstr(plan_heard.error, "clone: it copies 'pa:Tie'")
        || plan_is_stopped(x->w.h.w, plan_who[0]))
        return (kept_fail(t, "a reload can copy a type which its module may "
            "not write: %s", plan_heard.error));
    x->clones = false;
    return (judge_names(x, SHARE_STAYS, 3, t) && judge_holder(x, t)
        && judge_image(x, 3, t));
}

/* Gives pa:One to an entity, or takes it. */
static bool carry(const share_t *x, uint32_t e, bool has)
{
    static const uint32_t ONE[1] = { 1 };

    return (!bridge_write(x->w.h.w, plan_who[0], &(bridge_edit_t){ has
        ? BRIDGE_EDIT_ATTACH : BRIDGE_EDIT_DETACH, plan_find_type(x->w.h.w,
        "pa:One"), x->id[e], has ? ONE : nullptr }, 1)
        && !bridge_run_phase(x->w.h.w, "update"));
}

/* What an observer spawned in the last barrier of the phase lives at once. */
static bool judge_told(const share_t *x, rules_try_t *t)
{
    const plan_record_t *k = plan_heard.r;
    uint32_t made = 0;

    for (uint32_t h = 0; h < plan_heard.count; h++, k++) {
        if (strcmp(k->text, "made"))
            continue;
        made++;
        if (is_dead(x, (uint64_t)k->arg[0] << 32 | k->arg[1]))
            return (kept_fail(t, "an id that an observer got reads as dead"));
    }
    return (made || kept_fail(t, "no observer spawned"));
}

/* The last reload made this many entities, and each one of before lives. */
static bool judge_ids(share_t *x, uint32_t want, uint32_t step, rules_try_t *t)
{
    const uint32_t was = x->count;
    uint64_t id;
    bool ok = true;

    for (uint32_t i = 0; i < was; i++)
        if (is_dead(x, x->made[i]))
            return (kept_fail(t, "step %u: entity %u of %u is dead", step, i,
                was));
    for (uint32_t h = 0; ok && h < plan_heard.count; h++) {
        id = (uint64_t)plan_heard.r[h].arg[0] << 32 | plan_heard.r[h].arg[1];
        if (!strcmp(plan_heard.r[h].text, "made") && !is_dead(x, id))
            x->twice = !note_id(x, id) || x->twice;
    }
    if (x->twice)
        ok = kept_fail(t, "step %u: 2 entities have 1 id", step);
    if (ok && x->count - was != want * (x->modules - x->bare))
        ok = kept_fail(t, "step %u: a reload leaves %u new entities, and not "
            "%u for each of %u modules", step, x->count - was, want,
            x->modules - x->bare);
    return (ok && (!x->alive || (!bridge_spawn(x->w.h.w, plan_who[0], &id, 1)
        && (!is_dead(x, id) || kept_fail(t, "an id that the host just got "
        "reads as dead")) && (note_id(x, id) || kept_fail(t, "2 entities have "
        "the id %llx", (unsigned long long)id)))));
}

/*
** The entities that the shutdown of the next instance ties to others, and the ids
** that it can name: a first one, after what 1 of the modules just got, and the step
** to the next ones.
** Of 3 names after each other, 1 is of an id that no reload gave back before.
*/
static bool draw_ties(share_t *x, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t whose = rules_below(r, x->modules - x->bare);
    uint64_t id = 0;
    const bool ok = !bridge_spawn(x->w.h.w, plan_who[0], x->ties, SHARE_TIES)
        && !bridge_spawn(x->w.h.w, plan_who[whose], &id, 1)
        && !bridge_run_phase(x->w.h.w, "update");

    x->twice = (ok && !note_id(x, id)) || x->twice;
    x->after = (uint32_t)id + 1 + rules_below(r, 8 * SHARE_SPAWNS);
    x->near = 1 + rules_below(r, 4);
    x->seed = 1 + rules_below(r, 1000);
    x->split = 1 + rules_below(r, 3);
    x->spawns = SHARE_SPAWNS + 16 * rules_below(r, 2);
    return (ok || kept_fail(t, "no ids: %s", plan_heard.error));
}

/* A reload that is taken. An old instance that still runs takes its words too. */
static bool take(share_t *x, const uint32_t *takes, const uint32_t *ends,
    uint32_t step, rules_try_t *t)
{
    const uint32_t made = x->makes[0] + x->alive * x->last;

    if (!read_held(x, x->own.split, &x->held[0]))
        return (kept_fail(t, "no ids in the image"));
    if (act(x, takes, ends, SHARE_WORDS, step))
        return (kept_fail(t, "step %u: a reload that takes %u words, with %u "
            "of %u in use, is refused: %s", step, takes[0], x->used[0],
            x->share, plan_heard.error));
    if (!judge_names(x, SHARE_TAKEN, step, t))
        return (false);
    own(x, step);
    for (uint32_t i = 0; i < x->modules; i++) {
        x->used[i] += takes[i] + x->alive * x->ends[i];
        x->ends[i] = ends[i];
    }
    x->alive = true;
    x->last = x->makes[1];
    x->turned = !x->turned;
    return (judge_ids(x, made, step, t) && judge_image(x, step, t)
        && (carry(x, 1, false) || kept_fail(t, "no edit")));
}

static bool refuse(share_t *x, rules_rng_t *r, uint32_t step, uint32_t *ways,
    rules_try_t *t)
{
    const bool grows = x->grows && x->ends[0] && rules_below(r, 3);
    const bool early = !grows && !rules_below(r, 3);
    const uint32_t more = grows ? x->ends[0] + rules_below(r, 3)
        : x->modules > 1 ? 0
        : rules_below(r, 9);
    uint32_t takes[2];
    uint32_t ends[2];
    bridge_budget_t used = {};

    for (uint32_t i = 0; i < 2; i++) {
        takes[i] = rules_below(r, 9);
        ends[i] = rules_below(r, 5);
        x->makes[i] = rules_below(r, 3);
    }
    takes[0] = grows ? SHARE_WORDS - x->used[0] : takes[0];
    ways[2] += grows;
    forget(x);
    if (early && !carry(x, 1, true))
        return (kept_fail(t, "no edit"));
    if (early && !judge_told(x, t))
        return (false);
    if (!read_held(x, x->own.split, &x->held[0]))
        return (kept_fail(t, "no ids in the image"));
    if (!act(x, takes, ends, SHARE_WORDS + more, step)
        || plan_is_stopped(x->w.h.w, plan_who[0]) == early)
        return (kept_fail(t, "step %u: the reload is taken, or refused at "
            "another place: %s", step, plan_heard.error));
    x->seen = plan_heard.count;
    if (!judge_names(x, early ? SHARE_STAYS : SHARE_FAILED, step, t)
        || (!early && !judge_holder(x, t)))
        return (false);
    for (uint32_t i = 0; !early && i < x->modules; i++) {
        x->used[i] += x->ends[i] ? x->ends[i] + takes[i] : 0;
        ways[x->ends[i] != 0] += takes[i] != 0;
    }
    if (!early && x->ends[0] && x->share < SHARE_WORDS + more)
        x->share = SHARE_WORDS + more;
    x->alive = early;
    if (!judge_ids(x, early ? 0 : x->last, step, t)
        || !judge_image(x, step, t))
        return (false);
    (void)bridge_usage(x->w.h.w, &used, nullptr);
    return (used.persistent == 8ull * (x->share + (x->modules - 1)
        * SHARE_WORDS) || kept_fail(t, "step %u: the shares have %llu bytes, "
        "and the first one %u words", step, (unsigned long long)used.persistent,
        x->share));
}

static bool run(share_t *x, rules_rng_t *r, uint32_t *ways, rules_try_t *t)
{
    const uint32_t rounds = 1 + rules_below(r, SHARE_ROUNDS);
    static const uint8_t WORD[8];
    uint32_t takes[2] = {};
    uint32_t ends[2] = {};
    bool ok = true;

    for (uint32_t step = 1; ok && step < 2 * rounds; step += 2) {
        const bool last = step + 1 == 2 * rounds;

        x->grows = last && x->modules > 1;
        ok = draw_ties(x, r, t) && refuse(x, r, step, ways, t);
        for (uint32_t i = 0; i < 2; i++) {
            takes[i] = !last ? rules_below(r, 9) : (i ? SHARE_WORDS : x->share)
                - x->used[i] - x->alive * x->ends[i];
            ends[i] = last || rules_below(r, 2) ? 0 : 1 + rules_below(r, 4);
            x->makes[i] = rules_below(r, 3);
        }
        ok = ok && take(x, takes, ends, step + 1, t);
    }
    for (uint32_t i = 0; ok && i < x->modules; i++)
        ok = bridge_alloc(x->w.h.w, plan_who[i], WORD, 8) < 0
            || kept_fail(t, "%s has more left than it can have", plan_who[i]);
    return (ok);
}

bool olds_try_share(rules_rng_t *r, uint32_t *ways, rules_try_t *t)
{
    static share_t x;
    const uint32_t none[2] = {};
    bool ok;

    x = (share_t){ .w = { .wide = true, .roomy = true },
        .modules = 1 + rules_below(r, 2), .share = SHARE_WORDS,
        .spawns = SHARE_SPAWNS, .alive = true };
    x.ranged = rules_below(r, 2);
    x.w.set = set_world;
    x.w.ud = &x.ranged;
    x.bare = x.modules > 1 && !rules_below(r, 3);
    ok = !plan_open(&x.w) && !act(&x, none, none, SHARE_WORDS, 0);
    own(&x, 0);
    ok = ok && !bridge_spawn(x.w.h.w, plan_who[0], x.id, 2)
        && carry(&x, 0, true) && tie(&x);
    x.turned = true;
    ok = ok ? draw_ties(&x, r, t) && take(&x, none, none, 2, t)
        && refuse_clone(&x, t)
        && run(&x, r, ways, t)
        : kept_fail(t, "no world: %s", plan_heard.error);
    ways[3] += x.kept;
    ways[4] += x.went;
    ways[5] += x.news;
    plan_close(&x.w);
    return (ok);
}
