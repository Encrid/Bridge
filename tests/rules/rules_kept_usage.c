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
    bridge_budget_t last;
} usage_t;

/* 1 key: its use, its high-water now and before, and its budget. */
typedef struct {
    const char *name;
    uint64_t used;
    uint64_t most;
    uint64_t last;
    uint64_t budget;
    bool rises;
} usage_key_t;

#define USAGE_KEY(name, rises) { #name, (uint64_t)used->name, \
    (uint64_t)most->name, (uint64_t)last->name, (uint64_t)budget->name, \
    rises }

/*
** The use is at most the high-water, which is at most the budget. It never
** falls for a key that has a mark, and is the use now for each other key. A
** budget of 0 is one that the world gives.
*/
static bool judge_keys(const bridge_budget_t *budget, bridge_budget_t *last,
    const bridge_budget_t *used, const bridge_budget_t *most, rules_try_t *t)
{
    const usage_key_t keys[13] = { USAGE_KEY(entities, true),
        USAGE_KEY(tables, true), USAGE_KEY(persistent, true),
        USAGE_KEY(columns, true), USAGE_KEY(heap, true),
        USAGE_KEY(messages, true), USAGE_KEY(types, false),
        USAGE_KEY(systems, false), USAGE_KEY(modules, false),
        USAGE_KEY(terms, false), USAGE_KEY(sparse_sets, false),
        USAGE_KEY(direct_indexed, false), USAGE_KEY(references, true) };

    for (uint32_t i = 0; i < 13; i++) {
        const usage_key_t *k = &keys[i];

        if (k->used > k->most || (k->budget && k->most > k->budget)
            || (k->rises ? k->most < k->last : k->most != k->used))
            return (kept_fail(t, "%s uses %llu of %llu, with a most of %llu "
                "that was %llu", k->name, (unsigned long long)k->used,
                (unsigned long long)k->budget, (unsigned long long)k->most,
                (unsigned long long)k->last));
    }
    *last = *most;
    return (true);
}

bool kept_usage(const host_t *h, bridge_budget_t *last, rules_try_t *t)
{
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    (void)bridge_usage(h->w, &used, &most);
    return (judge_keys(&h->cfg.budget, last, &used, &most, t));
}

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
        if (rows[i].spans_peak > rows[i].spans)
            return (kept_fail(t, "%s had %u bytes of spans, of %u",
                rows[i].identity, rows[i].spans_peak, rows[i].spans));
    }
    u->gaps += most.persistent > used.persistent;
    if (!judge_keys(&u->w.h.cfg.budget, &u->last, &used, &most, t))
        return (false);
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
