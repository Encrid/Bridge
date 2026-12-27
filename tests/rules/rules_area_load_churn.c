/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_area_load.h"

/*
** The rule of churn: a round loads each module of a set and unloads it
** again, in an order of its own, beside a module that stays. The arena holds
** no more than the shares of the set and of the module that stays. After
** round 1 and after round N, the world holds the same: each count of
** bridge_usage, and the row of bridge_module_usage of the module that stays,
** its share of the persistent arena too. No load is refused, and the index
** of the entities is never out of step.
*/

static const char STAYS[] = "game:twostep@0.1.0";

constexpr uint32_t RAL_SET = 4;

typedef struct {
    const char *identity;
    const char *file;
    int64_t spawns;
} ral_churned_t;

static const ral_churned_t SET[RAL_SET] = {
    { "game:namer@0.1.0", "namer", 8 },
    { "game:ticker@0.1.0", "ticker-ten", 8 },
    { "game:typer@0.1.0", "typer", BRIDGE_NONE },
    { "game:user@0.1.0", "user", 8 }
};

static const char *const FIELDS[13] = { "entities", "tables", "types",
    "systems", "terms", "modules", "persistent", "columns", "sparse_sets",
    "direct_indexed", "references", "heap", "messages" };

typedef struct {
    bridge_budget_t used;
    bridge_module_usage_row_t stays;
} ral_held_t;

typedef struct {
    host_t h;
    uint32_t shares[RAL_SET];
    uint32_t refused;
    ral_held_t first;
} ral_churn_t;

static void take_held(bridge_world_t *w, ral_held_t *k)
{
    bridge_module_usage_row_t rows[RAL_MOST] = {};

    *k = (ral_held_t){};
    (void)bridge_usage(w, &k->used, nullptr);
    if (bridge_module_usage(w, rows, RAL_MOST) >= 1)
        k->stays = rows[0];
    k->stays.identity = nullptr;
    k->stays.spans_peak = 0;
}

static bool same_held(const ral_held_t *a, const ral_held_t *b, uint32_t n,
    rules_try_t *t)
{
    const uint64_t u[13] = { a->used.entities, a->used.tables, a->used.types,
        a->used.systems, a->used.terms, a->used.modules, a->used.persistent,
        a->used.columns, (uint64_t)a->used.sparse_sets,
        (uint64_t)a->used.direct_indexed, (uint64_t)a->used.references,
        (uint64_t)a->used.heap, (uint64_t)a->used.messages };
    const uint64_t v[13] = { b->used.entities, b->used.tables, b->used.types,
        b->used.systems, b->used.terms, b->used.modules, b->used.persistent,
        b->used.columns, (uint64_t)b->used.sparse_sets,
        (uint64_t)b->used.direct_indexed, (uint64_t)b->used.references,
        (uint64_t)b->used.heap, (uint64_t)b->used.messages };

    for (uint32_t i = 0; i < 13; i++)
        if (u[i] != v[i])
            return (kept_fail(t, "bridge_usage %s is %llu after round 1 and "
                "%llu after round %u", FIELDS[i], (unsigned long long)u[i],
                (unsigned long long)v[i], n));
    if (memcmp(&a->stays, &b->stays, sizeof(a->stays)))
        return (kept_fail(t, "the usage of the module that stays went from "
            "persistent %llu, entities %u, spans %u to %llu, %u, %u by round "
            "%u", (unsigned long long)a->stays.persistent, a->stays.entities,
            a->stays.spans, (unsigned long long)b->stays.persistent,
            b->stays.entities, b->stays.spans, n));
    return (true);
}

/* Draws an order of the set, with the typer before the user. */
static void draw_order(rules_rng_t *r, uint32_t *order, bool loads)
{
    uint32_t k;
    uint32_t keep;

    for (uint32_t i = 0; i < RAL_SET; i++)
        order[i] = i;
    for (uint32_t i = RAL_SET - 1; i > 0; i--) {
        k = rules_below(r, i + 1);
        keep = order[i];
        order[i] = order[k];
        order[k] = keep;
    }
    for (uint32_t i = 0; loads && i < RAL_SET; i++)
        for (uint32_t j = i + 1; j < RAL_SET; j++)
            if (order[i] == 3 && order[j] == 2) {
                order[i] = 2;
                order[j] = 3;
            }
}

static bool round_once(ral_churn_t *s, rules_rng_t *r, rules_try_t *t)
{
    uint32_t order[RAL_SET];
    bridge_artifact_t a;

    draw_order(r, order, true);
    for (uint32_t i = 0; i < RAL_SET; i++) {
        ral_state(&a, SET[order[i]].identity, SET[order[i]].file);
        a.cfg.spawns = SET[order[i]].spawns;
        a.cfg.persistent = s->shares[order[i]];
        s->refused += bridge_load(s->h.w, &a) != 0;
        if (rules_below(r, 2) && ral_frame(s->h.w))
            return (kept_fail(t, "a frame of a round was refused"));
    }
    draw_order(r, order, false);
    for (uint32_t i = 0; i < RAL_SET; i++)
        (void)bridge_unload(s->h.w, SET[order[i]].identity);
    if (ral_frame(s->h.w))
        return (kept_fail(t, "a frame after a round was refused"));
    return (true);
}

static bool churn(ral_churn_t *s, rules_rng_t *r, uint32_t rounds,
    rules_try_t *t)
{
    bridge_artifact_t a;
    ral_held_t now;
    bool ok;

    ral_state(&a, STAYS, "twostep");
    a.cfg.spawns = 8;
    a.cfg.persistent = 16;
    if (bridge_load(s->h.w, &a))
        return (kept_fail(t, "the module that stays was refused: %s",
            ral_last_error()));
    ok = round_once(s, r, t);
    take_held(s->h.w, &s->first);
    for (uint32_t n = 2; ok && n <= rounds; n++)
        ok = round_once(s, r, t);
    take_held(s->h.w, &now);
    if (ok && s->refused)
        return (kept_fail(t, "%u loads were refused: %s", s->refused,
            ral_last_error()));
    if (ok && ral_count(nullptr, "the entity index is out of step"))
        return (kept_fail(t, "the entity index is out of step"));
    return (ok && same_held(&s->first, &now, rounds, t));
}

bool rules_churn(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0xc4a2ull };
    static ral_churn_t s;
    uint32_t rounds = 3 + rules_below(&r, 3);
    uint32_t arena = 16;
    bool ok;

    s = (ral_churn_t){};
    for (uint32_t i = 0; i < RAL_SET; i++) {
        s.shares[i] = 8 * (3 + rules_below(&r, 6));
        arena += s.shares[i];
    }
    ral_init(&s.h);
    s.h.cfg.budget.persistent = arena;
    ok = ral_create(&s.h, t) && churn(&s, &r, rounds, t);
    ral_close(&s.h);
    printf("churn: seed %llu: %u rounds, an arena of %u bytes, %u loads "
        "refused\n", (unsigned long long)t->seed, rounds, arena, s.refused);
    return (ok && !t->why[0]);
}
