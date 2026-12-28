/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "rules_kept.h"

/*
** Each reload that states more gives a module 1 more range of the persistent
** arena, as the range of another module follows its last one. A new world has 1
** range for each module, until it takes the image. Then an unload gives back
** each range of a module, with one in use between each 2 of them, in both
** worlds: docs/extern/bridge.h.md, *Unloading*. At the end the arena is free,
** and a module that states all of it loads.
*/
constexpr uint32_t RANGES_MODULES = 3;
constexpr uint32_t RANGES_LEAST = 3;
constexpr uint32_t RANGES_MOST = 12;
constexpr uint32_t RANGES_STEP = 64;
constexpr uint32_t RANGES_SPACE = 7;

static const char *const NAMES[RANGES_MODULES + 1] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0", "pd:four@0.1.0" };

static void state(bridge_artifact_t *a, uint32_t i, int64_t persistent)
{
    host_state_plain(a, NAMES[i], nullptr);
    host_name_module(a, "ok");
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    a->cfg.persistent = persistent;
}

/* Each module gets its ranges 1 after another, in turns with the others. */
static bool grow(bridge_world_t *w, uint32_t modules, uint32_t ranges)
{
    bridge_artifact_t a;
    bool ok = true;

    for (uint32_t i = 0; ok && i < modules * ranges; i++) {
        state(&a, i % modules, (int64_t)RANGES_STEP * (i / modules + 1));
        ok = i < modules ? !bridge_load(w, &a) : !bridge_reload(w, &a, 1);
    }
    return (ok);
}

/* A new world with the same modules takes the image of the first one. */
static bool follow(bridge_world_t *w, bridge_world_t *from, uint32_t modules,
    uint32_t ranges)
{
    rules_bytes_t b;
    bridge_artifact_t a;
    bool ok = true;

    for (uint32_t i = 0; ok && i < modules; i++) {
        state(&a, i, (int64_t)RANGES_STEP * ranges);
        ok = !bridge_load(w, &a);
    }
    b = rules_take(from, -1);
    ok = ok && b.at && !bridge_apply_image(w, b.at, (uint64_t)b.len);
    free(b.at);
    return (ok);
}

static bool judge(bridge_world_t *w, uint64_t want, rules_try_t *t)
{
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    (void)bridge_usage(w, &used, &most);
    return ((uint64_t)used.persistent == want || kept_fail(t, "the shares of "
        "a world are %llu bytes, and not %llu", (unsigned long long)
        used.persistent, (unsigned long long)want));
}

/* The modules go in an order that starts at the one that the seed gives. */
static bool empty(const host_t *h, uint32_t modules, uint32_t ranges,
    rules_try_t *t)
{
    bridge_artifact_t a;
    bool ok = true;

    for (uint32_t i = 0; ok && i < modules; i++)
        ok = (!bridge_unload(h->w, NAMES[(i + t->seed) % modules])
            || kept_fail(t, "no unload: %s", plan_heard.error)) && judge(h->w,
            (uint64_t)RANGES_STEP * ranges * (modules - 1 - i), t);
    state(&a, RANGES_MODULES, h->cfg.budget.persistent);
    return (ok && (!bridge_load(h->w, &a) || kept_fail(t, "a module that "
        "states an arena that is free: %s", plan_heard.error)));
}

/*
** Every 2nd module goes, so each range has a gap before it. A new world with only
** the modules that stay takes that image: its list of gaps has room for 1 more
** than its ranges. A reload grows the first range into the gap after it, and is
** refused. For 1 step the piece that it gives back is 1 gap more, and then the
** world is as it was: docs/intern/region/region.c.md, *The room of the list*.
*/
static bool give_back(uint32_t step, rules_try_t *t)
{
    plan_world_t from = { .wide = true };
    plan_world_t to = { .wide = true };
    rules_bytes_t b[2] = {};
    bridge_artifact_t a;
    bool ok = !plan_open(&from) && !plan_open(&to);

    for (uint32_t i = 0; ok && i <= RANGES_MODULES; i++) {
        state(&a, i, (int64_t)RANGES_STEP * 4);
        ok = !bridge_load(from.h.w, &a) && (i % 2 == 0
            || !bridge_load(to.h.w, &a));
    }
    for (uint32_t i = 0; ok && i <= RANGES_MODULES; i += 2)
        ok = !bridge_unload(from.h.w, NAMES[i]);
    b[0] = ok ? rules_take(from.h.w, -1) : b[0];
    ok = b[0].at && !bridge_apply_image(to.h.w, b[0].at, (uint64_t)b[0].len);
    state(&a, 1, (int64_t)RANGES_STEP * 4 + 8 * step);
    host_name_module(&a, "noinit");
    ok = (ok && bridge_reload(to.h.w, &a, 1)) || kept_fail(t, "no refused "
        "reload: %s", plan_heard.error);
    b[1] = ok ? rules_take(to.h.w, -1) : b[1];
    ok = ok && (rules_same_section(b[0], b[1], RANGES_SPACE) || kept_fail(t,
        "a refused reload changed the gaps of the arena"));
    free(b[0].at);
    free(b[1].at);
    plan_close(&to);
    plan_close(&from);
    return (ok);
}

bool rules_kept_pieces(rules_rng_t *r, rules_try_t *t)
{
    const uint32_t modules = 2 + rules_below(r, RANGES_MODULES - 1);
    const uint32_t ranges = RANGES_LEAST + rules_below(r, RANGES_MOST
        - RANGES_LEAST + 1);
    plan_world_t from = { .wide = true };
    plan_world_t to = { .wide = true };
    bool ok = (!plan_open(&from) && !plan_open(&to) && grow(from.h.w, modules,
        ranges) && follow(to.h.w, from.h.w, modules, ranges)) || kept_fail(t,
        "no worlds: %s", plan_heard.error);

    ok = ok && empty(&from.h, modules, ranges, t)
        && empty(&to.h, modules, ranges, t);
    plan_close(&to);
    plan_close(&from);
    return (ok && give_back(1 + rules_below(r, 31), t));
}
