/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"
#include "rules_schedule.h"

constexpr uint32_t CHAIN_ENTITIES = 6;

/*
** Observer k hears T<k> enter, and attaches T<k+1>: so hop k of the chain
** of hops observers runs at barrier k after the write. The module before it
** hears each T<k> too, and changes nothing.
*/
static bool open_chain(plan_world_t *w, uint32_t hops, uint32_t passes,
    rules_try_t *t)
{
    static const char *const T[5] = { "pa:T0", "pa:T1", "pa:T2", "pa:T3",
        "pa:T4" };
    const plan_module_t quiet = { .identity = "pb:quiet@0.1.0",
        .file = "planned-two", .grants = T, .grant_count = 5 };
    const plan_module_t one = { .identity = "pa:one@0.1.0",
        .file = "planned" };
    plan_t p = {};

    w->passes = passes;
    schedule_add_types(&p, "pa", hops + 1);
    for (uint32_t k = 0; k < hops; k++)
        plan_add(&p, "o 1 %u.1.1 - - -", k);
    if (plan_open(w) || plan_load(w, &p, &quiet))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    p = (plan_t){};
    schedule_add_types(&p, "pa", hops + 1);
    for (uint32_t k = 0; k < hops; k++)
        plan_add(&p, "o 1 %u.1.1 - %u %u", k, k + 1, k + 1);
    return (!plan_load(w, &p, &one)
        || kept_fail(t, "no chain: %s", plan_heard.error));
}

/* The barrier of the record "told <k>" of id, and how many it has. */
static uint32_t find_hop(uint64_t id, uint32_t k, uint32_t *times)
{
    char text[8] = "told a";
    uint32_t barrier = UINT32_MAX;

    text[5] = (char)('a' + k);
    *times = 0;
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        if (!strcmp(plan_heard.r[i].text, text)
            && !strcmp(plan_heard.r[i].identity, "pa:one@0.1.0")
            && plan_heard.r[i].arg[1] == (uint32_t)id) {
            barrier = plan_heard.r[i].barriers;
            (*times)++;
        }
    return (barrier);
}

/*
** Id hears each hop once, hop k one barrier after hop k - 1. A hop that is
** past the passes waits for the next call.
*/
static bool check_one(uint64_t id, uint32_t i, uint32_t hops, uint32_t passes,
    rules_try_t *t)
{
    uint32_t times;
    uint32_t first = find_hop(id, 0, &times);
    uint32_t at;

    for (uint32_t k = 0; k < hops && !t->why[0]; k++) {
        at = find_hop(id, k, &times);
        if (times != (k < passes) || (times && at != first + k))
            snprintf(t->why, sizeof(t->why), "entity %u heard hop %u %u "
                "times, at barrier %d, and the rule tells it %u times, at %u",
                i, k, times, (int)(at - first), k < passes, k);
    }
    return (!t->why[0]);
}

/*
** The last observer that ran left T<passes> in its queue. A write of another
** module comes after it at the next barrier, so the value of the write stays.
*/
static bool write_over(plan_world_t *w, uint64_t id, uint32_t passes,
    rules_try_t *t)
{
    const char name[] = { 'p', 'a', ':', 'T', (char)('0' + passes), '\0' };
    const uint32_t value = 0xc0de0000u + passes;
    const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(w->h.w,
        name), id, &value };
    uint32_t is = 0;

    if (bridge_write(w->h.w, "pb:quiet@0.1.0", &e, 1)
        || bridge_read_value(w->h.w, id, e.type, (bridge_buffer_t){ &is,
        sizeof(is) }) != 1)
        return (kept_fail(t, "no value of a write: %s", plan_heard.error));
    return (is == value || kept_fail(t, "a write of %#x after the last "
        "observer gives %#x", value, is));
}

/*
** The init of a new module detaches T<passes>, which waits in the queue of the
** observer. So the detach comes after the attach, and the entity lacks it.
*/
static bool load_over(plan_world_t *w, uint64_t id, uint32_t passes,
    rules_try_t *t)
{
    char name[8];
    const char *const grants[1] = { name };
    const plan_module_t late = { .identity = "pc:late@0.1.0",
        .file = "planned-three", .grants = grants, .grant_count = 1 };
    plan_t p = {};
    int has;

    snprintf(name, sizeof(name), "pa:T%u", passes);
    plan_add(&p, "f %s 4", name);
    plan_add(&p, "i %u,%u", (uint32_t)(id >> 32), (uint32_t)id);
    plan_add(&p, "c 6 1 %u,1,0,0", PLAYED_DETACH);
    if (plan_load(w, &p, &late))
        return (kept_fail(t, "no late module: %s", plan_heard.error));
    has = bridge_read_value(w->h.w, id, plan_find_type(w->h.w, name),
        (bridge_buffer_t){});
    return ((!has && !bridge_unload(w->h.w, late.identity)) || kept_fail(t,
        "an init that detaches after the last observer gives %d: %s", has,
        plan_heard.error));
}

/*
** The init of a new module gives T0 to a new entity. The load runs the barriers
** of its passes too, so the entity hears its hops before the load ends.
*/
static bool load_round(plan_world_t *w, uint32_t hops, rules_try_t *t)
{
    static const char *const T[1] = { "pa:T0" };
    const plan_module_t gives = { .identity = "pc:gives@0.1.0",
        .file = "planned-three", .grants = T, .grant_count = 1 };
    plan_t p = {};
    uint32_t id = 0;

    plan_add(&p, "f %s 4", T[0]);
    plan_add(&p, "e 7 0 0 0 1 0 4 0 0 0 -");
    plan_forget();
    if (plan_load(w, &p, &gives))
        return (kept_fail(t, "no module that gives: %s", plan_heard.error));
    for (uint32_t i = 0; !id && i < plan_heard.count && i < PLAN_HEARD; i++)
        id = strcmp(plan_heard.r[i].text, "told a") ? 0
            : plan_heard.r[i].arg[1];
    if (!id || !check_one(id, 0, hops, w->passes, t))
        return (t->why[0] ? false : kept_fail(t, "no hop at a load"));
    return (!bridge_unload(w->h.w, gives.identity) || kept_fail(t,
        "no unload: %s", plan_heard.error));
}

/* Attaches T0 to a random part of new entities, in 1 write of the host. */
static bool write_round(plan_world_t *w, uint32_t hops, rules_try_t *t,
    rules_rng_t *r)
{
    uint64_t ids[CHAIN_ENTITIES];
    uint32_t count = 1 + rules_below(r, CHAIN_ENTITIES);
    bool ok;

    if (bridge_spawn(w->h.w, "pa:one@0.1.0", ids, count))
        return (false);
    plan_forget();
    if (!schedule_attach(w, ids, count, 0)) {
        snprintf(t->why, sizeof(t->why), "the write was refused: %s",
            plan_heard.error);
        return (false);
    }
    for (uint32_t i = 0; i < count && !t->why[0]; i++)
        (void)check_one(ids[i], i, hops, w->passes, t);
    ok = !t->why[0] && (rules_below(r, 2) ? write_over(w, ids[0], w->passes,
        t) : load_over(w, ids[0], w->passes, t));
    for (uint32_t k = w->passes; ok && k < hops; k++)
        ok = !bridge_write(w->h.w, "pa:one@0.1.0", nullptr, 0)
            || kept_fail(t, "no empty write: %s", plan_heard.error);
    return (ok);
}

/*
** What an observer queues applies at the next barrier, so a chain of n
** observers takes n barriers, each hop once: docs/extern/bridge_abi.h.md,
** observe. A write of the host runs the barriers of its passes, and no more.
** What the last observer queues comes before what a later call queues.
*/
bool rules_chain(rules_try_t *t)
{
    static plan_world_t w;
    rules_rng_t r = { t->seed ^ 0x6a09e667f3bcc909ull };
    uint32_t hops = 2 + rules_below(&r, 3);
    bool ok = true;

    for (uint32_t k = 0; ok && k < 2; k++) {
        w = (plan_world_t){};
        hops += k && hops < 4;
        ok = open_chain(&w, hops, k ? 2 + rules_below(&r, hops - 2) : hops,
            t);
        for (uint32_t i = 0; ok && i < 3; i++)
            ok = write_round(&w, hops, t, &r);
        ok = ok && load_round(&w, hops, t);
        plan_close(&w);
    }
    printf("chain: seed %llu: reached hops %u\n", (unsigned long long)t->seed,
        hops);
    return (ok);
}
