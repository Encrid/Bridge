/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "played.h"
#include "rules_kept.h"

/*
** 2 worlds of 1 seed get the same calls. In 1 frame, each queues the same
** count of values, all taken back in that frame, whose bytes differ. So the
** worlds are the same, and only the memory of their queues differs. Then an
** observer attaches lists, which wait in that memory for the next barrier.
** An image, a delta and the checksum are the same, before and after it.
*/
constexpr uint32_t REMAINS_ENTITIES = 6;
constexpr uint32_t REMAINS_CALLS = 8;
constexpr uint32_t REMAINS_FRAMES = 4;
constexpr uint32_t REMAINS_SEEDS = 5000;

typedef struct {
    rules_bytes_t image[2];
    rules_bytes_t delta[2];
    uint64_t sum[2];
} remains_t;

static uint32_t draw_seed(rules_rng_t *r)
{
    return (1 + rules_below(r, REMAINS_SEEDS));
}

/*
** The next seed from one on of a value of T1 whose items stay in the row, as
** many as count, or 1 to 3 of them. A list out of the row would leave its
** bytes in the heap of the world, not only in the queue.
*/
static uint32_t find_seed(uint32_t from, uint32_t count)
{
    const played_layout_t *l = &PLAYED[4];

    while (count ? played_count(l, from) != count : played_count(l, from)
        - 1u >= l->room)
        from += 2;
    return (from);
}

static void add_types(plan_t *p, rules_rng_t *r)
{
    static const uint32_t LAYOUTS[4] = { 1, 4, 6, 2 };
    const played_layout_t *l;

    for (uint32_t i = 0; i < 4; i++) {
        l = &PLAYED[LAYOUTS[i]];
        plan_add(p, "t %u %u %u %u pa:T%u %s", BRIDGE_STRUCT + 128u
            * LAYOUTS[i], 1 + (i ? rules_below(r, 2) : 0), l->size, l->align,
            i, l->desc);
    }
    plan_add(p, "o 1 0.1.1 - 0,1,2,3 -");
    plan_add(p, "a 1 0,1,2,3");
}

/* The values that differ, then the ones that both worlds keep. */
static void add_remains(plan_t *p, rules_rng_t *r, bool other)
{
    char line[2][PLAN_LINE] = {};
    int at[2] = {};
    uint32_t twin;
    uint32_t seed;
    uint32_t who;

    for (uint32_t i = 0; i < REMAINS_CALLS; i++) {
        who = 1 + rules_below(r, REMAINS_ENTITIES);
        seed = find_seed(draw_seed(r), 0);
        twin = find_seed(seed + 2, played_count(&PLAYED[4], seed));
        for (uint32_t k = 0; k < 2; k++) {
            at[k] += snprintf(line[k] + at[k], PLAN_LINE - (size_t)at[k],
                ",%u,%u,1,%u", PLAYED_ATTACH, who, !k && other ? twin
                : seed);
        }
    }
    plan_add(p, "c 0 2 %s%s", line[0] + 1, line[1]);
}

/* What the observer calls: most of it attaches a list. */
static void add_waiting(plan_t *p, rules_rng_t *r)
{
    static const uint32_t KINDS[4] = { PLAYED_ATTACH, PLAYED_ATTACH,
        PLAYED_ATTACH, PLAYED_DETACH };
    char line[PLAN_LINE] = "";
    int at = 0;

    for (uint32_t i = 0; i < REMAINS_CALLS; i++) {
        at += snprintf(line + at, sizeof(line) - (size_t)at, "%s%u,%u,%u,%u",
            i ? "," : "", KINDS[rules_below(r, 4)], 1 + rules_below(r,
                REMAINS_ENTITIES), 1 + rules_below(r, 3), draw_seed(r));
    }
    plan_add(p, "c 2 1 %s", line);
}

static plan_t make_plan(uint64_t seed, bool other)
{
    rules_rng_t r = { seed * 0x9e3779b97f4a7c15ull + 131 };
    plan_t p = {};

    add_types(&p, &r);
    plan_add(&p, "c 0 1 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0");
    add_remains(&p, &r, other);
    plan_add(&p, "c 0 3 %u,1,0,%u", PLAYED_ATTACH, draw_seed(&r));
    add_waiting(&p, &r);
    return (p);
}

static bool take(remains_t *s, uint32_t k, bridge_world_t *w, int64_t since)
{
    s->image[k] = rules_take(w, -1);
    s->delta[k] = rules_take(w, since);
    return (s->image[k].len > 0 && s->delta[k].len > 0
        && !bridge_checksum(w, &s->sum[k]));
}

/* Runs a world, and takes its state while the changes wait and after it. */
static bool run_world(remains_t *s, uint64_t seed, bool other,
    rules_try_t *t)
{
    static const plan_module_t MODULE = { .identity = "pa:one@0.1.0",
        .file = "planned" };
    const plan_t p = make_plan(seed, other);
    plan_world_t w = { .wide = true, .roomy = true };
    bool ok = !plan_open(&w) && !plan_load(&w, &p, &MODULE);
    int64_t since = -1;

    for (uint32_t i = 0; ok && i < REMAINS_FRAMES; i++) {
        since = i == 2 ? bridge_read_tick(w.h.w) : since;
        ok = !bridge_run_phase(w.h.w, "update")
            && (i < 2 || take(s, i - 2, w.h.w, since));
    }
    if (!ok)
        ok = kept_fail(t, "the world failed: %s", plan_heard.error);
    plan_close(&w);
    return (ok);
}

bool rules_remains(rules_try_t *t)
{
    static const char *const WHEN[2] = { "while the changes wait",
        "after the barrier" };
    remains_t s[2] = {};
    bool ok = run_world(&s[0], t->seed, false, t)
        && run_world(&s[1], t->seed, true, t);

    for (uint32_t k = 0; ok && k < 2; k++)
        ok = rules_same(s[0].image[k], s[1].image[k], t, WHEN[k])
            && rules_same(s[0].delta[k], s[1].delta[k], t, WHEN[k])
            && (s[0].sum[k] == s[1].sum[k] || kept_fail(t,
                "the checksums differ %s", WHEN[k]));
    for (uint32_t k = 0; k < 4; k++) {
        free(s[k / 2].image[k % 2].at);
        free(s[k / 2].delta[k % 2].at);
    }
    return (ok);
}
