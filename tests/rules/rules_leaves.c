/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** A module goes, and with it its types, one at a time from the last. A module
** that stays found these types, and its observers hear each step. The module
** has a singleton too, which has a value in 1 of 2 worlds. No table with no row
** is left, and the budget has the room that each step needs. The entities that
** stay keep the values of the types that stay, also after new entities took
** the memory that the unload left.
*/
constexpr uint32_t LEAVES_TYPES = 3;
constexpr uint32_t LEAVES_ENTITIES = 6;
constexpr uint32_t LEAVES_WATCHERS = 2;
constexpr uint32_t LEAVES_TERMS = 3;
constexpr uint32_t LEAVES_OWN = 1;
constexpr uint32_t LEAVES_ALL = 2 * LEAVES_ENTITIES;
constexpr uint32_t LEAVES_WORDS = 5;
constexpr uint32_t LEAVES_FULL = 64;

static const char GOES[] = "pa:one@0.1.0";
static const char STAYS[] = "pb:two@0.1.0";
static const char *const NAMES[LEAVES_TYPES + 2] = { "pb:X", "pa:T0",
    "pa:T1", "pa:T2", "pa:One" };

/* A term has a type of NAMES, and says if the entity has it or has it not. */
typedef struct {
    uint32_t type[LEAVES_TERMS];
    bool no[LEAVES_TERMS];
    uint32_t terms;
} leaves_watcher_t;

/* A toggle of the module that stays: no observer has a term on it. */
typedef struct {
    uint64_t id;
    uint32_t x;
    uint32_t bag[LEAVES_WORDS];
    bool has_x;
    bool has_bag;
    bool on;
    bool dead;
} leaves_kept_t;

typedef struct {
    plan_world_t w;
    uint32_t policy[LEAVES_TYPES];
    leaves_watcher_t k[LEAVES_WATCHERS];
    uint64_t ids[LEAVES_ENTITIES];
    uint32_t has[LEAVES_ENTITIES];
    uint32_t values[LEAVES_ENTITIES][LEAVES_TYPES + 1];
    bool lone;
    uint32_t keeps;
    leaves_kept_t rest[LEAVES_ALL];
} leaves_t;

/* What an observer hears of 1 entity at 1 step. */
typedef struct {
    uint32_t e;
    uint32_t events;
    uint32_t mask;
    uint32_t value;
} leaves_said_t;

/* The owed triggers of each step. */
typedef struct {
    leaves_said_t step[LEAVES_TYPES][LEAVES_ENTITIES];
    uint32_t count[LEAVES_TYPES];
} leaves_owed_t;

static void draw(leaves_t *s, rules_rng_t *r)
{
    for (uint32_t k = 0; k < LEAVES_TYPES; k++)
        s->policy[k] = 1 + rules_below(r, 3);
    for (uint32_t i = 0; i < LEAVES_WATCHERS; i++) {
        const uint32_t from = rules_below(r, LEAVES_TYPES + 1);

        s->k[i].terms = 1 + rules_below(r, LEAVES_TERMS);
        for (uint32_t n = 0; n < s->k[i].terms; n++) {
            s->k[i].type[n] = (from + n) % (LEAVES_TYPES + 1);
            s->k[i].no[n] = n && rules_below(r, 2);
        }
    }
    for (uint32_t e = 0; e < LEAVES_ENTITIES; e++)
        s->has[e] = rules_below(r, 16);
    s->lone = rules_below(r, 2);
    s->keeps = 1 + rules_below(r, 3);
}

static void set_keeps(host_t *h, void *ud)
{
    const leaves_t *s = ud;

    h->cfg.table_keep = s->keeps;
}

static bool load_both(leaves_t *s, rules_rng_t *r)
{
    const plan_module_t goes = { .identity = GOES, .file = "planned" };
    const plan_module_t stays = { .identity = STAYS, .file = "planned-two",
        .grants = &NAMES[LEAVES_OWN], .grant_count = LEAVES_TYPES + 1 };
    plan_t p = {};
    plan_t q = {};
    char terms[32];

    for (uint32_t k = 0; k < LEAVES_TYPES; k++) {
        plan_add(&p, "p %u", s->policy[k]);
        plan_add(&p, "t 1 %u 4 4 %s { uint32_t v; }", 1 + rules_below(r, 3),
            NAMES[k + LEAVES_OWN]);
    }
    plan_add(&p, "p %u", s->policy[0]);
    plan_add(&p, "t 1 %u 4 4 pa:One { uint32_t v; }",
        (uint32_t)BRIDGE_SINGLETON);
    plan_add(&q, "t 1 1 4 4 pb:X { uint32_t v; }");
    for (uint32_t k = 0; k <= LEAVES_TYPES; k++)
        plan_add(&q, "f %s 4", NAMES[k + LEAVES_OWN]);
    plan_add(&q, "t 1 %u 20 4 pb:Bag { uint32_t v[5]; }",
        (uint32_t)BRIDGE_TOGGLE);
    plan_add(&q, "t 1 %u 4 4 pb:Full { uint32_t v; }",
        (uint32_t)BRIDGE_TOGGLE);
    plan_add(&q, "s update %u.1.1 - -", LEAVES_TYPES + LEAVES_OWN + 1);
    for (uint32_t i = 0; i < LEAVES_WATCHERS; i++) {
        terms[0] = 0;
        for (uint32_t n = 0; n < s->k[i].terms; n++)
            (void)snprintf(terms + strlen(terms), sizeof(terms)
                - strlen(terms), "%s%u.1.%u", n ? "," : "", s->k[i].type[n],
                s->k[i].no[n] ? 2u : 1u);
        plan_add(&q, "o 7 %s - - -", terms);
    }
    plan_add(&q, "o 7 %u.1.1 - - -", LEAVES_TYPES + LEAVES_OWN);
    return (!plan_open(&s->w) && !plan_load(&s->w, &p, &goes)
        && !plan_load(&s->w, &q, &stays));
}

static bool fill(leaves_t *s, rules_rng_t *r)
{
    bridge_edit_t e[LEAVES_ENTITIES * (LEAVES_TYPES + 1) + 1];
    uint32_t n = 0;

    if (bridge_spawn(s->w.h.w, STAYS, s->ids, LEAVES_ENTITIES))
        return (false);
    for (uint32_t i = 0; i < LEAVES_ENTITIES * (LEAVES_TYPES + 1); i++) {
        const uint32_t k = i % (LEAVES_TYPES + 1);
        uint32_t *value = &s->values[i / (LEAVES_TYPES + 1)][k];

        *value = 1 + rules_below(r, 1000);
        if (s->has[i / (LEAVES_TYPES + 1)] >> k & 1)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
                s->w.h.w, NAMES[k]), s->ids[i / (LEAVES_TYPES + 1)], value };
    }
    if (s->lone)
        e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
            NAMES[LEAVES_TYPES + LEAVES_OWN]), 0, &s->values[0][0] };
    return (!n || !bridge_write(s->w.h.w, STAYS, e, n));
}

/* Gives the type pb:Bag to the entities from a place, and turns some off. */
static bool fill_bags(leaves_t *s, uint32_t from, rules_rng_t *r)
{
    const uint32_t bag = plan_find_type(s->w.h.w, "pb:Bag");
    const uint32_t x = plan_find_type(s->w.h.w, NAMES[0]);
    static const uint32_t OFF = 0;
    bridge_edit_t e[3 * LEAVES_ENTITIES];
    leaves_kept_t *k;
    uint32_t n = 0;

    for (uint32_t i = 0; i < LEAVES_ENTITIES; i++) {
        k = &s->rest[from + i];
        k->id = s->ids[i];
        k->has_bag = rules_below(r, 3);
        k->on = rules_below(r, 2);
        for (uint32_t w = 0; w < LEAVES_WORDS; w++)
            k->bag[w] = 1 + rules_below(r, 1000);
        if (k->has_bag)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, bag, k->id, k->bag };
        if (k->has_bag && !k->on)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_TOGGLE, bag, k->id, &OFF };
        k->has_x = from ? rules_below(r, 2) : s->has[i] & 1;
        k->x = from ? k->bag[0] + 7 : s->values[i][0];
        if (from && k->has_x)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, x, k->id, &k->x };
    }
    return (!n || !bridge_write(s->w.h.w, STAYS, e, n));
}

static bool judge_kept(const leaves_t *s, uint32_t count, rules_try_t *t)
{
    const uint32_t bag = plan_find_type(s->w.h.w, "pb:Bag");
    const uint32_t x = plan_find_type(s->w.h.w, NAMES[0]);
    const leaves_kept_t *k;
    uint32_t got[LEAVES_WORDS];
    bool ok = true;

    for (uint32_t i = 0; ok && i < count; i++) {
        k = &s->rest[i];
        ok = bridge_read_value(s->w.h.w, k->id, x, (bridge_buffer_t){ got, 4 })
            == (k->dead ? BRIDGE_READ_DEAD : k->has_x)
            && (k->dead || !k->has_x || got[0] == k->x)
            && bridge_read_value(s->w.h.w, k->id, bag, (bridge_buffer_t){ got,
            sizeof(got) }) == (k->dead ? BRIDGE_READ_DEAD : !k->has_bag ? 0
            : k->on ? 1 : BRIDGE_READ_OFF) && (k->dead || !k->has_bag
            || !memcmp(got, k->bag, sizeof(got)));
        if (!ok)
            return (kept_fail(t, "entity %u of %u does not keep its values",
                i, count));
    }
    return (true);
}

/* An entity dies by the policy of a type that it has, in the order of these. */
static void end_kept(leaves_t *s)
{
    leaves_kept_t *k;
    uint32_t has;

    for (uint32_t i = 0; i < LEAVES_ENTITIES; i++) {
        k = &s->rest[i];
        has = s->has[i];
        for (uint32_t n = LEAVES_TYPES; n; n--) {
            if (!(has >> n & 1))
                continue;
            has &= ~(1u << n);
            k->dead = k->dead || s->policy[n - 1] == BRIDGE_DELETE
                || (s->policy[n - 1] == BRIDGE_SWEEP && !has && !k->has_bag);
        }
    }
}

/*
** The host takes an image, turns 1 half of the toggles off, and applies the
** image. The system of the next phase runs before a barrier. It finds as many
** bits on as the count says: docs/extern/bridge_abi.h.md, *Storage layouts*.
*/
static bool judge_applied(const leaves_t *s, bridge_edit_t *e, rules_try_t *t)
{
    static const uint32_t OFF = 0;
    const rules_bytes_t was = rules_take(s->w.h.w, -1);
    bool ok;

    for (uint32_t i = 0; i < LEAVES_FULL / 2; i++) {
        e[i].kind = BRIDGE_EDIT_TOGGLE;
        e[i].value = &OFF;
    }
    ok = was.len > 0 && !bridge_write(s->w.h.w, STAYS, e, LEAVES_FULL / 2)
        && !bridge_run_phase(s->w.h.w, "update")
        && !bridge_apply_image(s->w.h.w, was.at, (uint64_t)was.len)
        && !bridge_run_phase(s->w.h.w, "update");
    free(was.at);
    return (ok || kept_fail(t, "no phase after the image: %s",
        plan_heard.error));
}

/*
** As many entities as the bits of a word get a toggle that no other has. A
** system then finds as many bits on as the count says, also after an image.
*/
static bool judge_full(const leaves_t *s, rules_try_t *t)
{
    static uint64_t ids[LEAVES_FULL];
    static bridge_edit_t e[LEAVES_FULL];
    const uint32_t type = plan_find_type(s->w.h.w, "pb:Full");

    if (bridge_spawn(s->w.h.w, STAYS, ids, LEAVES_FULL))
        return (kept_fail(t, "no ids: %s", plan_heard.error));
    for (uint32_t i = 0; i < LEAVES_FULL; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, type, ids[i], ids };
    if (bridge_write(s->w.h.w, STAYS, e, LEAVES_FULL)
        || bridge_run_phase(s->w.h.w, "update"))
        return (kept_fail(t, "no full table: %s", plan_heard.error));
    return (judge_applied(s, e, t));
}

/*
** The systems that stay find each toggle right after the unload. New entities
** come then, and each value stays as it was.
*/
static bool judge_after(leaves_t *s, rules_rng_t *r, rules_try_t *t)
{
    end_kept(s);
    if (bridge_run_phase(s->w.h.w, "update"))
        return (kept_fail(t, "no phase: %s", plan_heard.error));
    if (!judge_kept(s, LEAVES_ENTITIES, t))
        return (false);
    if (bridge_spawn(s->w.h.w, STAYS, s->ids, LEAVES_ENTITIES)
        || !fill_bags(s, LEAVES_ENTITIES, r))
        return (kept_fail(t, "no write after the unload: %s",
            plan_heard.error));
    return (judge_kept(s, LEAVES_ALL, t));
}

static bool is_matched(const leaves_watcher_t *k, uint32_t has)
{
    bool ok = true;

    for (uint32_t n = 0; n < k->terms; n++)
        ok = ok && (has >> k->type[n] & 1) != k->no[n];
    return (ok);
}

/* What a leave tells: the values that the entity had before the step. */
static void put_removed(const leaves_t *s, const leaves_watcher_t *k,
    leaves_said_t *one)
{
    for (uint32_t n = 0; n < k->terms; n++)
        one->mask |= (k->no[n] ? 0u : 1u) << n;
    one->value = s->values[one->e][k->type[0]];
}

/*
** Takes the types away in the model. BRIDGE_DELETE takes the entity, and
** BRIDGE_SWEEP takes one that has nothing left.
*/
static void owe(const leaves_t *s, const leaves_watcher_t *k,
    leaves_owed_t *o)
{
    uint32_t has[LEAVES_ENTITIES];

    *o = (leaves_owed_t){};
    memcpy(has, s->has, sizeof(has));
    for (uint32_t i = 0; i < LEAVES_TYPES * LEAVES_ENTITIES; i++) {
        const uint32_t step = i / LEAVES_ENTITIES;
        const uint32_t type = LEAVES_TYPES - 1 - step;
        leaves_said_t one = { .e = i % LEAVES_ENTITIES };
        const uint32_t was = has[one.e];
        const bool had = is_matched(k, was);

        if (!(was >> (type + LEAVES_OWN) & 1))
            continue;
        has[one.e] = s->policy[type] == BRIDGE_DELETE ? 0
            : was & ~(1u << (type + LEAVES_OWN));
        if (had == is_matched(k, has[one.e]))
            continue;
        one.events = had ? BRIDGE_ON_LEAVE : BRIDGE_ON_ENTER;
        if (had)
            put_removed(s, k, &one);
        o->step[step][o->count[step]++] = one;
    }
}

/* The trigger n that observer i says, with the value after it. */
static bool read_said(const leaves_t *s, uint32_t i, uint32_t *at,
    leaves_said_t *one)
{
    char told[8] = "told a";
    char gone[16] = "removed a";
    const plan_record_t *h = plan_heard.r;

    told[5] = (char)('a' + i);
    gone[8] = (char)('a' + i);
    while (*at < plan_heard.count && strcmp(h[*at].text, told))
        ++*at;
    if (*at >= plan_heard.count)
        return (false);
    *one = (leaves_said_t){ .e = LEAVES_ENTITIES, .events = h[*at].arg[0] };
    for (uint32_t e = 0; e < LEAVES_ENTITIES; e++)
        if ((uint32_t)s->ids[e] == h[*at].arg[1])
            one->e = e;
    ++*at;
    if (*at < plan_heard.count && !strcmp(h[*at].text, gone)) {
        one->mask = h[*at].arg[0];
        one->value = h[*at].arg[1];
    }
    return (true);
}

/* Takes what the step owes of the entity of said, if its events are in it. */
static bool take(leaves_owed_t *o, uint32_t step, leaves_said_t *said)
{
    leaves_said_t *list = o->step[step];
    uint32_t n = 0;

    while (n < o->count[step] && list[n].e != said->e)
        n++;
    if (n == o->count[step] || (list[n].events & ~said->events)
        || (list[n].events == BRIDGE_ON_LEAVE && (list[n].mask != said->mask
        || list[n].value != said->value)))
        return (false);
    said->events &= ~list[n].events;
    list[n] = list[--o->count[step]];
    return (true);
}

/*
** The observer hears the steps in their order, and each trigger has the
** events of its step. The last one of a step and the first one of the next
** are 1 trigger if they are of 1 entity.
*/
static bool judge(const leaves_t *s, uint32_t i, uint32_t twice[2],
    rules_try_t *t)
{
    leaves_owed_t o;
    leaves_said_t one;
    uint32_t heard[LEAVES_ENTITIES] = {};
    uint32_t step = 0;
    uint32_t at = 0;

    owe(s, &s->k[i], &o);
    while (read_said(s, i, &at, &one)) {
        const uint32_t events = one.events;

        while (step < LEAVES_TYPES && one.events && (!o.count[step]
            || take(&o, step, &one)))
            step += !o.count[step];
        if (one.events || one.e == LEAVES_ENTITIES)
            return (kept_fail(t, "observer %u hears events %u of entity %u "
                "with mask %u and value %u at step %u, and the model has no "
                "such one", i, events, one.e, one.mask, one.value, step));
        twice[0] += heard[one.e]++ == 1;
        twice[1] += events == (BRIDGE_ON_ENTER | BRIDGE_ON_LEAVE);
    }
    while (step < LEAVES_TYPES && !o.count[step])
        step++;
    return (step == LEAVES_TYPES || kept_fail(t, "observer %u hears nothing "
        "of entity %u at step %u", i, o.step[step][0].e, step));
}

/* The observer of the singleton hears it leave, if it had a value. */
static bool judge_rest(const leaves_t *s, rules_try_t *t)
{
    static bridge_table_row_t rows[64];
    const int n = bridge_list_tables(s->w.h.w, rows, 64);
    leaves_said_t one;
    uint32_t at = 0;
    uint32_t told = 0;

    while (read_said(s, LEAVES_WATCHERS, &at, &one)) {
        told++;
        if (one.events != BRIDGE_ON_LEAVE || one.value != s->values[0][0])
            told = UINT32_MAX - 64;
    }
    if (told != s->lone)
        return (kept_fail(t, "the observer of the singleton hears %u leaves, "
            "and the model says %u", told, s->lone));
    for (int i = 0; i < n && i < 64; i++)
        if (!rows[i].rows)
            return (kept_fail(t, "the table %u has no row, and it is left",
                rows[i].table));
    return (!plan_heard.error[0] || kept_fail(t, "the unload says \"%s\"",
        plan_heard.error));
}

/*
** An unload removes the types of a module one at a time, and an observer
** hears each entity one time for each step that changes its match:
** docs/extern/bridge_abi.h.md, *observe*.
*/
bool rules_leaves(rules_try_t *t)
{
    static leaves_t s;
    static uint32_t twice[2];
    rules_rng_t r = { t->seed ^ 0xbb67ae8584caa73bull };
    bool ok = true;

    for (uint32_t i = 0; ok && i < 16; i++) {
        s = (leaves_t){ .w = { .wide = true, .set = set_keeps, .ud = &s } };
        draw(&s, &r);
        ok = (load_both(&s, &r) && fill(&s, &r) && fill_bags(&s, 0, &r))
            || kept_fail(t, "no world: %s", plan_heard.error);
        plan_forget();
        ok = ok && (!bridge_unload(s.w.h.w, GOES) || kept_fail(t,
            "no unload: %s", plan_heard.error));
        for (uint32_t k = 0; ok && k < LEAVES_WATCHERS; k++)
            ok = judge(&s, k, twice, t);
        ok = ok && judge_rest(&s, t) && judge_after(&s, &r, t)
            && (i || judge_full(&s, t));
        plan_close(&s.w);
    }
    rules_need("an entity that an observer hears 2 times", twice[0]);
    rules_need("a trigger of 2 steps", twice[1]);
    return (ok);
}
