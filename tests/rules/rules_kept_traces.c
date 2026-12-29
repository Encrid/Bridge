/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "rules_kept.h"

/*
** Two worlds get the same values. Then each one gets values of its own, in
** types with a cell for each entity, and loses them again. What went leaves
** no byte, so the images are the same: docs/extern/bridge.h.md,
** *bridge_take_image*.
*/
constexpr uint32_t TRACES_TYPES = 4;
constexpr uint32_t TRACES_IDS = 6;
constexpr uint32_t TRACES_TURNS = 6;

static const char ME[] = "pa:one@0.1.0";
static const char GUEST[] = "pb:two@0.1.0";
static const char *const NAMES[TRACES_TYPES] = { "pa:Set", "pa:Cell",
    "pa:One", "pa:Text" };
static const uint32_t KINDS[TRACES_TYPES] = { BRIDGE_SPARSE_SET,
    BRIDGE_DIRECT_INDEXED, BRIDGE_SINGLETON, BRIDGE_DIRECT_INDEXED };

typedef struct {
    plan_world_t w[2];
    uint64_t ids[TRACES_IDS];
    uint32_t has[TRACES_IDS];
} traces_t;

static bool load_guest(traces_t *s, uint32_t i, uint32_t storage)
{
    const plan_module_t m = { .identity = GUEST, .file = i ? "planned-four"
        : "planned-three" };
    plan_t p = {};

    plan_add(&p, "t 1 %u 16 4 pb:Cell { uint32_t v[4]; }",
        storage);
    return (!plan_load(&s->w[i], &p, &m));
}

/*
** A second module gives each entity a value, which differs between the worlds,
** and goes. It then comes again with a cell for each entity, which lies where
** these values were, and no entity has one.
*/
static bool visit(traces_t *s, rules_rng_t *r, rules_try_t *t)
{
    bool ok = true;

    for (uint32_t i = 0; ok && i < 2; i++) {
        ok = load_guest(s, i, BRIDGE_TABLE);
        for (uint32_t k = 0; ok && k < TRACES_IDS; k++) {
            const uint32_t v[4] = { (uint32_t)rules_next(r), k, i, 1 };
            const bridge_edit_t e = { BRIDGE_EDIT_ATTACH, plan_find_type(
                s->w[i].h.w, "pb:Cell"), s->ids[k], v };

            ok = !bridge_write(s->w[i].h.w, GUEST, &e, 1);
        }
        ok = ok && !bridge_unload(s->w[i].h.w, GUEST)
            && load_guest(s, i, BRIDGE_DIRECT_INDEXED);
    }
    return (ok || kept_fail(t, "no visit: %s", plan_heard.error));
}

/* Gives entity k the type, with a drawn value, or takes it. */
static bool edit(const plan_world_t *w, const traces_t *s, rules_rng_t *r,
    const uint32_t at[2], bool gives)
{
    alignas(8) uint32_t v[4] = { 8, 1 + rules_below(r, 8),
        (uint32_t)rules_next(r), (uint32_t)rules_next(r) };
    const bridge_edit_t e = { gives ? BRIDGE_EDIT_ATTACH
        : BRIDGE_EDIT_DETACH, plan_find_type(w->h.w, NAMES[at[1]]),
        at[1] == 2 ? 0 : s->ids[at[0]], gives ? v : nullptr };

    return (!bridge_write(w->h.w, ME, &e, 1));
}

/* The last entity lacks a cell if no other place of a value is free. */
static bool open_worlds(traces_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint64_t draw = rules_next(r);
    uint32_t all = 11;
    bool ok = true;

    for (uint32_t k = 0; k < TRACES_IDS; k++) {
        s->has[k] = rules_below(r, 16) & (k ? 11u : 15u);
        all &= s->has[k];
    }
    if ((all & 10) == 10 && s->has[0] & 4)
        s->has[TRACES_IDS - 1] &= ~2u;
    for (uint32_t i = 0; ok && i < 2; i++) {
        rules_rng_t same = { draw };
        plan_t p = {};

        s->w[i] = (plan_world_t){ .wide = true };
        for (uint32_t k = 0; k < TRACES_TYPES; k++) {
            const uint32_t words = 1u << (draw >> 2 * k & 3) % 3;

            if (k == 3)
                plan_add(&p, "t 1 %u 8 4 %s { bridge_text_t s; }", KINDS[k],
                    NAMES[k]);
            else
                plan_add(&p, "t 1 %u %u 4 %s { uint32_t v[%u]; }", KINDS[k],
                    4 * words, NAMES[k], words);
        }
        ok = plan_open_one(&s->w[i], i, &p, s->ids, TRACES_IDS);
        for (uint32_t n = 0; ok && n < TRACES_IDS * TRACES_TYPES; n++)
            ok = !(s->has[n / TRACES_TYPES] >> n % TRACES_TYPES & 1)
                || edit(&s->w[i], s, &same, (uint32_t[]){ n / TRACES_TYPES,
                    n % TRACES_TYPES }, true);
    }
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

/* A place of a value that no entity has, or false if there is none. */
static bool draw_place(const traces_t *s, rules_rng_t *r, uint32_t at[2])
{
    constexpr uint32_t PLACES = TRACES_IDS * (TRACES_TYPES - 1);
    const uint32_t first = rules_below(r, PLACES);

    for (uint32_t i = 0; i < PLACES; i++) {
        const uint32_t k = (first + i) % PLACES;

        at[1] = 1 + k % (TRACES_TYPES - 1);
        at[0] = at[1] == 2 ? 0 : k / (TRACES_TYPES - 1);
        if (!(s->has[at[0]] >> at[1] & 1))
            return (true);
    }
    return (false);
}

bool rules_traces(rules_try_t *t)
{
    static traces_t s;
    rules_rng_t r = { t->seed ^ 0xa54ff53a5f1d36f1ull };
    rules_bytes_t b[2] = {};
    uint32_t at[2];
    bool ok;

    s = (traces_t){};
    ok = open_worlds(&s, &r, t);
    for (uint32_t n = 0; ok && n < 2 * TRACES_TURNS; n++)
        if (draw_place(&s, &r, at))
            ok = (edit(&s.w[n % 2], &s, &r, at, true)
                && edit(&s.w[n % 2], &s, &r, at, false))
                || kept_fail(t, "no write: %s", plan_heard.error);
        else
            ok = kept_fail(t, "no place for a value");
    ok = ok && visit(&s, &r, t);
    for (uint32_t i = 0; ok && i < 2; i++) {
        ok = !bridge_run_phase(s.w[i].h.w, "update");
        b[i] = rules_take(s.w[i].h.w, -1);
    }
    ok = ok && rules_same(b[0], b[1], t, "a world that lost other values");
    for (uint32_t i = 0; i < 2; i++) {
        free(b[i].at);
        plan_close(&s.w[i]);
    }
    return (ok);
}
