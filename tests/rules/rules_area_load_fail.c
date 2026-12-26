/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_load.h"

/*
** The rule of max_system_failures: a system counts 1 up for each failed run
** and 1 down for each clean run of its own, never for a run of another. The
** module stops at the frame where a count reaches its max_system_failures,
** and BRIDGE_NO_LIMIT never stops it. bridge_list_modules gives each loaded
** module in load order, RUNNING or STOPPED. A stopped module of on_error
** fail stops the world: each later call is refused, but the unload of that
** module, which lets the world run again.
*/

static const char FLAKY[] = "test:flaky@0.1.0";
static const char STEADY[] = "game:twostep@0.1.0";

typedef struct {
    const char *file;
    uint32_t of;
    uint32_t fails;
} ral_flaky_t;

static const ral_flaky_t VARIANTS[4] = { { "flaky-always", 1, 1 },
    { "flaky-third", 3, 1 }, { "flaky-twothirds", 3, 2 },
    { "flaky-calm", 1, 1 } };

typedef struct {
    const ral_flaky_t *f;
    int64_t most;
    enum bridge_on_error on_error;
    bool flaky_first;
    uint32_t frames;
    uint32_t stop;
} ral_plan_t;

enum { RAL_STOPPED, RAL_RAN, RAL_WORLD, RAL_NO_LIMIT, RAL_CALM, RAL_KINDS };

static const char *const KINDS[RAL_KINDS] = { "stopped modules",
    "modules that ran to the end", "stopped worlds", "BRIDGE_NO_LIMIT",
    "calm systems beside" };

/* The frame where the module stops, or 0, by the rule above. */
static uint32_t find_stop(const ral_plan_t *p)
{
    uint32_t count = 0;

    for (uint32_t k = 1; k <= p->frames; k++) {
        if ((k - 1) % p->f->of < p->f->fails)
            count++;
        else if (count)
            count--;
        if (p->most > 0 && count >= (uint64_t)p->most)
            return (k);
    }
    return (0);
}

/*
** Trial 0 stops a world, 1 forgives a third, 2 has no limit, 3 has a calm
** system beside, 4 reaches 2 failures in 3; the others are drawn.
*/
static void plan(ral_plan_t *p, rules_rng_t *r, uint32_t trial)
{
    uint32_t v = rules_below(r, 4);

    p->most = rules_below(r, 6);
    p->most = p->most ? p->most : BRIDGE_NO_LIMIT;
    p->on_error = rules_below(r, 2) ? BRIDGE_FAIL : BRIDGE_SKIP;
    p->flaky_first = rules_below(r, 2);
    p->frames = 3 + rules_below(r, 10);
    if (trial == 0) {
        v = 0;
        p->most = 1 + rules_below(r, 3);
        p->on_error = BRIDGE_FAIL;
    }
    if (trial == 1) {
        v = 1;
        p->most = 2 + rules_below(r, 3);
        p->frames = 3 * (uint32_t)p->most - 2 + rules_below(r, 3);
    }
    p->most = trial == 2 ? BRIDGE_NO_LIMIT : p->most;
    v = trial == 3 ? 3 : v;
    p->most = trial == 3 ? 1 + rules_below(r, 3) : p->most;
    if (trial == 4) {
        v = 2;
        p->most = 3;
        p->frames = 5 + rules_below(r, 4);
    }
    p->f = &VARIANTS[v];
    p->stop = find_stop(p);
}

/* The false variant late moves each stop the rule says 1 frame later. */
static void move_late(ral_plan_t *p, const rules_try_t *t)
{
    if (t->flag && !strcmp(t->flag, "late") && p->stop)
        p->stop = p->stop < p->frames ? p->stop + 1 : 0;
}

static bool load_both(host_t *h, const ral_plan_t *p, rules_try_t *t)
{
    bridge_artifact_t a[2];
    int first = p->flaky_first ? 1 : 0;

    ral_state(&a[0], STEADY, "twostep");
    a[0].cfg.spawns = 8;
    ral_state(&a[1], FLAKY, p->f->file);
    a[1].cfg.max_system_failures = p->most;
    a[1].cfg.on_error = p->on_error;
    if (bridge_load(h->w, &a[first]) || bridge_load(h->w, &a[1 - first]))
        return (ral_why(t, "a load was refused: %s", ral_last_error()));
    return (true);
}

static bool check_frame(host_t *h, const ral_plan_t *p, uint32_t k,
    rules_try_t *t)
{
    bool stopped = p->stop && k >= p->stop;
    bool world = stopped && p->on_error == BRIDGE_FAIL;
    ral_module_t want[2] = { { STEADY, BRIDGE_RUNNING },
        { FLAKY, stopped ? BRIDGE_STOPPED : BRIDGE_RUNNING } };
    ral_module_t flipped[2] = { want[1], want[0] };
    char said[160];
    int rc = ral_frame(h->w);

    snprintf(said, sizeof(said), "module '%s' is stopped: its system 'trip' "
        "reached its max_system_failures of %lld", FLAKY,
        (long long)p->most);
    if (rc != (world ? 1 : 0))
        return (ral_why(t, "frame %u gave %d", k, rc));
    if (ral_count(nullptr, said) != (stopped ? 1u : 0u))
        return (ral_why(t, "after frame %u, '%s' was said %u times", k, said,
            ral_count(nullptr, said)));
    if (!world != !ral_count(nullptr, "the world has stopped: module "
        "'test:flaky@0.1.0' was stopped and its on_error is fail"))
        return (ral_why(t, "after frame %u, the world stop is wrong", k));
    return (ral_list(h->w, p->flaky_first ? flipped : want, 2, t));
}

static bool end(host_t *h, const ral_plan_t *p, rules_try_t *t)
{
    bool world = p->stop && p->on_error == BRIDGE_FAIL;
    uint32_t ran = p->stop ? p->stop : p->frames;
    const ral_module_t steady[1] = { { STEADY, BRIDGE_RUNNING } };

    if (world && !bridge_unload(h->w, STEADY))
        return (ral_why(t, "a stopped world unloaded another module"));
    if (bridge_unload(h->w, FLAKY))
        return (ral_why(t, "the unload of the flaky module was refused"));
    if (ral_count(nullptr, "the world runs again: module 'test:flaky@0.1.0' "
        "is unloaded, and it goes on without it") != (world ? 1u : 0u))
        return (ral_why(t, "the unload let the world run again %u times",
            ral_count(nullptr, "the world runs again")));
    if (ral_frame(h->w))
        return (ral_why(t, "a frame after the unload was refused"));
    if (ral_logs(FLAKY, "trip", 0, nullptr) != ran)
        return (ral_why(t, "trip ran %u times, and the rule says %u",
            ral_logs(FLAKY, "trip", 0, nullptr), ran));
    return (ral_list(h->w, steady, 1, t));
}

static bool run_trial(const ral_plan_t *p, rules_try_t *t, uint32_t *seen)
{
    host_t h;
    bool ok;

    ral_init(&h);
    ok = ral_create(&h, t) && load_both(&h, p, t);
    for (uint32_t k = 1; ok && k <= p->frames; k++)
        ok = check_frame(&h, p, k, t);
    ok = ok && end(&h, p, t);
    ral_close(&h);
    seen[RAL_STOPPED] += p->stop != 0;
    seen[RAL_RAN] += p->stop == 0;
    seen[RAL_WORLD] += p->stop && p->on_error == BRIDGE_FAIL;
    seen[RAL_NO_LIMIT] += p->most == BRIDGE_NO_LIMIT;
    seen[RAL_CALM] += p->f == &VARIANTS[3] && p->stop;
    if (!ok)
        (void)ral_why(t, "?");
    return (ok);
}

bool rules_fail(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0xfa11ull };
    uint32_t seen[RAL_KINDS] = {};
    ral_plan_t p;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 8; i++) {
        plan(&p, &r, i);
        move_late(&p, t);
        ok = run_trial(&p, t, seen);
        if (!ok)
            printf("fail: seed %llu: trial %u: %s, max %lld, on_error %u, "
                "%u frames, stop at %u\n", (unsigned long long)t->seed, i,
                p.f->file, (long long)p.most, p.on_error, p.frames, p.stop);
    }
    if (ok)
        ral_reach("fail", t, KINDS, seen, RAL_KINDS);
    return (ok && !t->why[0]);
}
