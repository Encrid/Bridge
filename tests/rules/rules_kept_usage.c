/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

constexpr uint32_t USAGE_MODULES = 5;

static const char *const NAMES[USAGE_MODULES] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0", "pd:four@0.1.0", "sliced:sliced@0.1.0" };

typedef struct {
    plan_world_t w;
    bool loaded[USAGE_MODULES];
    uint32_t alive;
    uint32_t gaps;
} usage_t;

/* The rows of the modules sum to the world, with the entities alive. */
static bool judge(usage_t *u, rules_try_t *t)
{
    bridge_module_usage_row_t rows[USAGE_MODULES];
    const int n = bridge_module_usage(u->w.h.w, rows, USAGE_MODULES);
    bridge_budget_t used = {};
    bridge_budget_t most = {};
    uint64_t persistent = 0;
    uint64_t systems = 0;
    uint64_t entities = u->alive;

    (void)bridge_usage(u->w.h.w, &used, &most);
    for (int i = 0; i < n; i++) {
        persistent += rows[i].persistent;
        systems += rows[i].systems + rows[i].observers;
        entities += rows[i].entities;
    }
    u->gaps += most.persistent > used.persistent;
    if (used.persistent == persistent && used.systems == systems
        && used.entities == entities)
        return (true);
    return (kept_fail(t, "%d modules hold %llu bytes, %llu systems and, with "
        "%u alive, %llu ids. The world says %llu, %u and %llu", n,
        (unsigned long long)persistent, (unsigned long long)systems, u->alive,
        (unsigned long long)entities, (unsigned long long)used.persistent,
        used.systems, (unsigned long long)used.entities));
}

static bool load(usage_t *u, uint32_t i, rules_rng_t *r)
{
    bridge_artifact_t a;
    const bool last = i + 1 == USAGE_MODULES;

    if (last)
        host_state_guarded(&a, NAMES[i], "sliced-none");
    else
        host_state_plain(&a, NAMES[i], nullptr);
    if (!last)
        host_name_module(&a, "planned");
    a.cfg.split = last ? (uint8_t)(2 + rules_below(r, 3)) : 1;
    a.cfg.spawns = 1 + rules_below(r, 30);
    a.cfg.persistent = 1 + rules_below(r, 200);
    return (!bridge_load(u->w.h.w, &a));
}

/* Loads a module, unloads it, or spawns 1 entity of a loaded one. */
static bool step(usage_t *u, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t i = rules_below(r, USAGE_MODULES);
    uint64_t id;
    bool ok;

    if (!u->loaded[i]) {
        ok = load(u, i, r);
        u->loaded[i] = true;
    } else if (rules_below(r, 2)) {
        ok = !bridge_spawn(u->w.h.w, NAMES[i], &id, 1);
        u->alive++;
    } else {
        ok = !bridge_unload(u->w.h.w, NAMES[i]);
        u->loaded[i] = false;
    }
    return (ok || kept_fail(t, "a step on %s was refused: %s", NAMES[i],
        plan_heard.error));
}

/*
** What the modules hold sums to what the world uses, after each load, each
** unload and each spawn: docs/extern/bridge.h.md, *bridge_module_usage_row_t*.
*/
bool rules_usage(rules_try_t *t)
{
    static usage_t u;
    rules_rng_t r = { t->seed ^ 0xeb44accab455d165ull };
    bool ok;

    u = (usage_t){};
    ok = !plan_open(&u.w) || kept_fail(t, "no world: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < 48; i++)
        ok = step(&u, &r, t) && judge(&u, t);
    if (ok && !u.gaps)
        ok = kept_fail(t, "no unload left a gap");
    plan_close(&u.w);
    return (ok);
}
