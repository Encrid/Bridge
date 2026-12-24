/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_schedule.h"

constexpr uint32_t PAIRS_MOST = 3;

static const char *const KINDS[3] = { "valid", "before-not-a-system",
    "after-not-a-system" };

/*
** Names that are no full name of a system: empty, of 2 or 4 parts, with an
** empty part, with a version, or with a name part longer than 127.
*/
static const char *pick_bad(rules_rng_t *r)
{
    static const char *const BAD[7] = { "", "pa:sa", "pa:one:sa:sb",
        "pa::sa", ":one:sa", "pa:one@0.1.0:sa", "pa:one:"
        "nnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnn"
        "nnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnn"
        "nnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnn" };

    return (BAD[rules_below(r, 7)]);
}

/* 2 distinct full names, the earlier of the list first: so no cycle. */
static void pick_good(bridge_order_t *pair, rules_rng_t *r)
{
    static const char *const GOOD[4] = { "pa:one:sa", "pa:one:sb",
        "pb:two:sa", "pc:far:sz" };
    uint32_t a = rules_below(r, 3);
    uint32_t b = a + 1 + rules_below(r, 3 - a);

    *pair = (bridge_order_t){ GOOD[a], GOOD[b] };
}

/* Fills count pairs of 2 distinct full names, then spoils 1, if any. */
static uint32_t make_pairs(bridge_order_t *pairs, uint32_t count, uint32_t kind,
    rules_rng_t *r)
{
    uint32_t at = rules_below(r, count);

    for (uint32_t i = 0; i < count; i++)
        pick_good(&pairs[i], r);
    if (kind == 1)
        pairs[at].before = pick_bad(r);
    if (kind == 2)
        pairs[at].after = pick_bad(r);
    return (at);
}

/* A pair that names no system is refused with its index, and valid ones not. */
static bool run_trial(plan_world_t *w, uint32_t kind, rules_try_t *t,
    rules_rng_t *r)
{
    bridge_order_t pairs[PAIRS_MOST];
    uint32_t count = 1 + rules_below(r, PAIRS_MOST);
    bool lie = t->flag && !strcmp(t->flag, "lie");
    char want[64] = "a lie";
    int refused;
    uint32_t at = make_pairs(pairs, count, kind, r);

    if (!lie || kind)
        snprintf(want, sizeof(want), "[order] pair %u does not name two "
            "systems", at);
    plan_forget();
    refused = bridge_set_order(w->h.w, pairs, count);
    if ((kind || lie) && (!refused || !plan_said(want)))
        snprintf(t->why, sizeof(t->why), "%s: gave %d and said '%s', and the "
            "rule refuses it with '%s'", KINDS[kind], refused,
            plan_heard.error, want);
    else if (!kind && refused)
        snprintf(t->why, sizeof(t->why), "valid: refused: %s",
            plan_heard.error);
    return (!t->why[0]);
}

/*
** Each pair of [order] names two systems in full, namespace:module:system,
** else the order is refused with the index of the pair:
** docs/extern/bridge.h.md, bridge_order_t. The flag lie claims a refusal
** of each valid order.
*/
bool rules_pairs(rules_try_t *t)
{
    static plan_world_t w;
    rules_rng_t r = { t->seed ^ 0x510e527fade682d1ull };
    uint32_t reached[3] = {};
    uint32_t kind;
    bool ok;

    w = (plan_world_t){};
    ok = !plan_open(&w);
    for (uint32_t i = 0; ok && i < 12; i++) {
        kind = i % 3;
        ok = run_trial(&w, kind, t, &r);
        reached[kind] += ok;
    }
    plan_close(&w);
    printf("pairs: seed %llu: reached %s %u, %s %u, %s %u\n",
        (unsigned long long)t->seed, KINDS[0], reached[0], KINDS[1],
        reached[1], KINDS[2], reached[2]);
    return (ok && reached[0] && reached[1] && reached[2]);
}
