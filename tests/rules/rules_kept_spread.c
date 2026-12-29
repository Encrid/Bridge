/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** A world has 1 table and many direct-indexed types and singletons with texts.
** Each of them holds 2 blocks of [budget] columns: its values, and the cells of
** its texts. The versions of a module fill [budget] types and then leave out
** every other type, and each time the new types are larger than what is free.
** So the blocks that stay lie far apart, with more free ranges between them
** than there are types. Bridge knows each range: the world takes its own image,
** and all is free after the last type went.
*/
constexpr uint32_t SPREAD_TYPES = 16;
constexpr uint32_t SPREAD_ROUNDS = 4;
constexpr uint32_t SPREAD_FIRST = 256;

static const char ME[] = "pb:one@0.1.0";

typedef struct {
    uint32_t words;
    uint32_t texts;
    bool single;
} spread_type_t;

typedef struct {
    plan_world_t w;
    spread_type_t type[SPREAD_TYPES];
} spread_t;

static void set_budget(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.tables = 1;
    h->cfg.budget.sparse_sets = BRIDGE_NONE;
    h->cfg.budget.direct_indexed = SPREAD_TYPES;
    h->cfg.budget.entities = 16;
    h->cfg.budget.columns = 1 << 22;
    if (!plan_room.far)
        h->cfg.budget.types = SPREAD_TYPES;
}

/* A type of 0 words is left out. */
static bool load(spread_t *s, bool reload, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .guarded = true, .reload = reload, .spawns = 4 };
    plan_t p = {};

    for (uint32_t k = 0; k < SPREAD_TYPES; k++) {
        const spread_type_t *c = &s->type[k];

        if (c->words && c->texts)
            plan_add(&p, "t 1 %u %u 4 pb:S%u { bridge_text_t s[%u]; "
                "uint32_t v[%u]; }", c->single ? BRIDGE_SINGLETON
                : BRIDGE_DIRECT_INDEXED, c->words * 4 + c->texts * 8, k,
                c->texts, c->words);
        else if (c->words)
            plan_add(&p, "t 1 %u %u 4 pb:S%u { uint32_t v[%u]; }",
                BRIDGE_DIRECT_INDEXED, c->words * 4, k, c->words);
    }
    return ((!plan_load(&s->w, &p, &m) && kept_carry(&s->w, &s->w, -1, t))
        || kept_fail(t, "no version with other types: %s",
            plan_heard.error));
}

/*
** The first type leaves a hole for the cells of the first round, which is too
** small for a block of values. The second one stays above it.
*/
bool rules_kept_spread(rules_rng_t *r, rules_try_t *t)
{
    spread_t s = { .w = { .set = set_budget } };
    bridge_budget_t used = {};
    bool ok;

    s.type[0].words = 64;
    s.type[1].words = 1;
    ok = !plan_open(&s.w) && load(&s, false, t);
    s.type[0].words = 0;
    ok = ok && load(&s, true, t);
    for (uint32_t i = 0; ok && i < 2 * SPREAD_ROUNDS; i++) {
        for (uint32_t k = 0, n = 0; k < SPREAD_TYPES; k++) {
            spread_type_t *c = &s.type[k];

            if (i % 2 == 0 && !c->words)
                *c = (spread_type_t){ SPREAD_FIRST << i / 2, 1u << i,
                    !rules_below(r, 8) };
            else if (i % 2 && c->words == SPREAD_FIRST << i / 2 && n++ % 2)
                *c = (spread_type_t){};
        }
        ok = load(&s, true, t);
    }
    ok = ok && ((!bridge_unload(s.w.h.w, ME) && !bridge_usage(s.w.h.w, &used,
        nullptr) && !used.columns) || kept_fail(t, "%llu bytes of the "
            "columns stay with no type: %s", (unsigned long long)used.columns,
            plan_heard.error));
    plan_close(&s.w);
    return (ok);
}
