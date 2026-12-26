/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_area_load.h"

/*
** The rule of a reload of a stopped module: a module whose system fails at
** each frame stops at the frame of its max_system_failures. A reload gives a
** record that runs, whatever the old record was, and it keeps the rows. When
** the stopped module stopped the world, its reload lets the world run again,
** and before it, the world refuses each other load.
*/

static const char OLD[] = "game:ticker@0.1.0";
static const char NEW[] = "game:ticker@0.2.0";

enum { RAL_SKIPPED, RAL_WORLDS, RAL_REFUSED, RAL_KINDS };

static const char *const KINDS[RAL_KINDS] = { "stops of on_error skip",
    "stopped worlds", "loads refused by a stopped world" };

typedef struct {
    int64_t most;
    enum bridge_on_error on_error;
    uint32_t before;
    uint32_t after;
} ral_plan_t;

static void state_ticker(bridge_artifact_t *a, const char *id,
    const char *file)
{
    ral_state(a, id, file);
    a->cfg.spawns = 32;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

static bool run_old(host_t *h, const ral_plan_t *p, rules_try_t *t,
    uint32_t *seen)
{
    bool world = p->on_error == BRIDGE_FAIL;
    bridge_artifact_t a;
    uint32_t arg[2] = {};
    int rc;

    state_ticker(&a, OLD, "ticker-trip");
    a.cfg.max_system_failures = p->most;
    a.cfg.on_error = p->on_error;
    if (bridge_load(h->w, &a))
        return (ral_why(t, "the load was refused: %s", ral_last_error()));
    for (uint32_t k = 1; k <= p->before; k++) {
        rc = ral_frame(h->w);
        if (rc != (world && k >= p->most ? 1 : 0))
            return (ral_why(t, "frame %u of the old gave %d", k, rc));
    }
    if (ral_logs(OLD, "tick", UINT32_MAX, arg) != (uint32_t)p->most
        || arg[0] != 100 + (uint32_t)p->most)
        return (ral_why(t, "the old ticked %u times to %u, and the rule says "
            "%lld", ral_logs(OLD, "tick", 0, nullptr), arg[0],
            (long long)p->most));
    ral_state(&a, "game:other@0.1.0", "fp");
    rc = bridge_load(h->w, &a);
    seen[RAL_REFUSED] += rc != 0;
    if (rc != (world ? 1 : 0))
        return (ral_why(t, "another load gave %d", rc));
    if (!world && bridge_unload(h->w, "game:other@0.1.0"))
        return (ral_why(t, "the unload of the other was refused"));
    return (true);
}

static bool run_new(host_t *h, const ral_plan_t *p, rules_try_t *t)
{
    const ral_module_t want[1] = { { NEW, BRIDGE_RUNNING } };
    bool world = p->on_error == BRIDGE_FAIL;
    bridge_artifact_t a;
    uint32_t arg[2] = {};

    state_ticker(&a, NEW, "ticker-ten");
    if (bridge_reload(h->w, &a, 1))
        return (ral_why(t, "the reload was refused: %s", ral_last_error()));
    if (ral_count(nullptr, "the world runs again: module 'game:ticker@0.2.0' "
        "is back") != (world ? 1u : 0u))
        return (ral_why(t, "the reload let the world run again: %u times",
            ral_count(nullptr, "the world runs again")));
    if (!ral_list(h->w, want, 1, t))
        return (false);
    for (uint32_t k = 1; k <= p->after; k++)
        if (ral_frame(h->w))
            return (ral_why(t, "frame %u after the reload was refused", k));
    if (ral_logs(NEW, "tick", UINT32_MAX, arg) != p->after
        || arg[0] != 100 + (uint32_t)p->most + 10 * p->after || arg[1] != 10)
        return (ral_why(t, "the new ticked %u times to %u %u, and the rule "
            "says %u to %u", ral_logs(NEW, "tick", 0, nullptr), arg[0],
            arg[1], p->after, 100 + (uint32_t)p->most + 10 * p->after));
    return (true);
}

bool rules_revive(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0x2e01ull };
    uint32_t seen[RAL_KINDS] = {};
    ral_plan_t p;
    host_t h;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 4; i++) {
        p.most = 1 + rules_below(&r, 4);
        p.on_error = i % 2 ? BRIDGE_FAIL : BRIDGE_SKIP;
        p.before = (uint32_t)p.most + rules_below(&r, 3);
        p.after = 1 + rules_below(&r, 3);
        ral_init(&h);
        ok = ral_create(&h, t) && run_old(&h, &p, t, seen)
            && run_new(&h, &p, t);
        ral_close(&h);
        seen[RAL_SKIPPED] += p.on_error == BRIDGE_SKIP;
        seen[RAL_WORLDS] += p.on_error == BRIDGE_FAIL;
        if (!ok)
            printf("revive: seed %llu: trial %u: max %lld, on_error %u, %u "
                "frames, then %u\n", (unsigned long long)t->seed, i, (long long)p.most,
                p.on_error, p.before, p.after);
    }
    if (ok)
        ral_reach("revive", t, KINDS, seen, RAL_KINDS);
    return (ok && !t->why[0]);
}
