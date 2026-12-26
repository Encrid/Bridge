/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_schedule.h"

constexpr uint32_t CHAIN_ENTITIES = 6;

/*
** Observer k hears T<k> enter, and attaches T<k+1>: so hop k of the chain
** of hops observers runs at barrier k after the write. The module before it
** hears each T<k> too, and changes nothing.
*/
static bool open_chain(plan_world_t *w, uint32_t hops, rules_try_t *t)
{
    static const char *const T[5] = { "pa:T0", "pa:T1", "pa:T2", "pa:T3",
        "pa:T4" };
    const plan_module_t quiet = { .identity = "pb:quiet@0.1.0",
        .file = "planned-two", .grants = T, .grant_count = 5 };
    const plan_module_t one = { .identity = "pa:one@0.1.0",
        .file = "planned" };
    plan_t p = {};

    w->passes = hops;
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

/* Id hears each hop once, hop k one barrier after hop k - 1. */
static bool check_one(uint64_t id, uint32_t i, uint32_t hops, rules_try_t *t)
{
    uint32_t times;
    uint32_t first = find_hop(id, 0, &times);
    uint32_t at;

    for (uint32_t k = 0; k < hops && !t->why[0]; k++) {
        at = find_hop(id, k, &times);
        if (times != 1 || at != first + k)
            snprintf(t->why, sizeof(t->why), "entity %u heard hop %u %u "
                "times, at barrier %d, and the rule tells it once, at %u", i,
                k, times, (int)(at - first), k);
    }
    return (!t->why[0]);
}

/* Attaches T0 to a random part of new entities, in 1 write of the host. */
static bool write_round(plan_world_t *w, uint32_t hops, rules_try_t *t,
    rules_rng_t *r)
{
    uint64_t ids[CHAIN_ENTITIES];
    uint32_t count = 1 + rules_below(r, CHAIN_ENTITIES);

    if (bridge_spawn(w->h.w, "pa:one@0.1.0", ids, count))
        return (false);
    plan_forget();
    if (!schedule_attach(w, ids, count, 0)) {
        snprintf(t->why, sizeof(t->why), "the write was refused: %s",
            plan_heard.error);
        return (false);
    }
    for (uint32_t i = 0; i < count && !t->why[0]; i++)
        (void)check_one(ids[i], i, hops, t);
    return (!t->why[0]);
}

/*
** What an observer queues applies at the next barrier, so a chain of n
** observers takes n barriers, each hop once: docs/extern/bridge_abi.h.md,
** observe. A write of the host runs the barriers of its passes.
*/
bool rules_chain(rules_try_t *t)
{
    static plan_world_t w;
    rules_rng_t r = { t->seed ^ 0x6a09e667f3bcc909ull };
    uint32_t hops = 2 + rules_below(&r, 3);
    bool ok;

    w = (plan_world_t){};
    ok = open_chain(&w, hops, t);
    for (uint32_t i = 0; ok && i < 3; i++)
        ok = write_round(&w, hops, t, &r);
    plan_close(&w);
    printf("chain: seed %llu: reached hops %u\n", (unsigned long long)t->seed,
        hops);
    return (ok);
}
