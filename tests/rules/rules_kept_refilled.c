/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "rules_kept.h"

/*
** A host takes more ids than the block of a module has, so Bridge fills the
** block again before the next barrier. It can find fewer free ids than the
** block has room for. A reload can state fewer spawns, and then the block gives
** ids back. An image can lie between 2 spawns of one tick. A delta since it gives
** the peer the same block as an image: docs/extern/bridge.h.md,
** *bridge_take_delta*.
*/
constexpr uint32_t REFILLED_TURNS = 16;
constexpr uint32_t REFILLED_SPAWNS = 24;
constexpr uint32_t REFILLED_IDS = 64;

typedef struct {
    plan_world_t w[2];
    uint64_t ids[REFILLED_IDS];
    uint32_t live;
    uint32_t spawns;
    uint32_t left;
    bool mixed;
    bool brief;
} refilled_t;

static const char ME[] = "pa:one@0.1.0";

static void set_refilled(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.budget.entities = REFILLED_IDS;
}

/* A barrier fills the block again, with as many ids as are free. */
static void fill_block(refilled_t *s)
{
    const uint32_t most = REFILLED_IDS - 1 - s->live;

    s->left = s->spawns < most ? s->spawns : most;
    s->mixed = false;
    s->brief = false;
}

static bool load(refilled_t *s, uint32_t i, bool reload)
{
    const plan_module_t m = { .identity = ME, .file = i ? "planned-two"
        : "planned", .guarded = true, .spawns = s->spawns,
        .reload = reload };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:T { uint32_t v; }");
    plan_add(&p, "s update 0.1.1 - -");
    return (!plan_load(&s->w[i], &p, &m));
}

/*
** Takes some ids. The block is mixed if it has ids of before the refill, and
** brief if the refill found too few.
*/
static bool take_ids(refilled_t *s, rules_rng_t *r)
{
    const uint32_t count = 1 + rules_below(r, s->spawns);
    const uint32_t most = REFILLED_IDS - 1 - s->live;
    const uint32_t full = s->spawns < most ? s->spawns : most;

    if (bridge_spawn(s->w[0].h.w, ME, s->ids + s->live, count)
        != (count > (s->left > full ? s->left : full)))
        return (false);
    if (count > (s->left > full ? s->left : full))
        return (true);
    if (count > s->left) {
        s->mixed = s->left != 0;
        s->brief = full < s->spawns;
        s->left = full;
    }
    s->left -= count;
    s->live += count;
    return (true);
}

/* Destroys some entities, if few ids are free or by chance. */
static bool free_ids(refilled_t *s, rules_rng_t *r)
{
    const uint32_t count = rules_below(r, s->live + 1);
    bridge_edit_t e[REFILLED_IDS];
    bool ok;

    for (uint32_t i = 0; i < count; i++)
        e[i] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0,
            s->ids[s->live - 1 - i], nullptr };
    ok = !bridge_write(s->w[0].h.w, ME, e, count)
        && !bridge_run_phase(s->w[0].h.w, "update");
    s->live -= count;
    fill_block(s);
    return (ok);
}

/* The peer takes an image between 2 spawns of a tick. */
static bool take_between(refilled_t *s, rules_rng_t *r, rules_try_t *t)
{
    static uint32_t count[3];

    if (!kept_carry(&s->w[0], &s->w[1], -1, t))
        return (false);
    count[0] += s->mixed;
    count[1] += s->mixed && s->brief;
    s->mixed = false;
    if (rules_below(r, 2) && !take_ids(s, r))
        return (kept_fail(t, "a spawn of %u left: %s", s->left,
            plan_heard.error));
    count[2] += s->mixed;
    rules_need("images after a refill of a block with ids left", count[0]);
    rules_need("such images where the refill found too few ids", count[1]);
    rules_need("images before such a refill of the same tick", count[2]);
    return (true);
}

static bool step(refilled_t *s, rules_rng_t *r, rules_try_t *t)
{
    const int64_t since = bridge_read_tick(s->w[0].h.w);

    if (!take_ids(s, r) || !take_ids(s, r))
        return (kept_fail(t, "a spawn of %u left: %s", s->left,
            plan_heard.error));
    if (!take_between(s, r, t))
        return (false);
    if (rules_below(r, 2)) {
        s->spawns = 1 + rules_below(r, REFILLED_SPAWNS);
        if (!load(s, 0, true))
            return (kept_fail(t, "no reload: %s", plan_heard.error));
    }
    if (bridge_run_phase(s->w[0].h.w, "update"))
        return (kept_fail(t, "no phase: %s", plan_heard.error));
    fill_block(s);
    if (!kept_carry(&s->w[0], &s->w[1], since, t))
        return (false);
    return (free_ids(s, r) || kept_fail(t, "no destroy: %s",
        plan_heard.error));
}

bool rules_kept_refilled(rules_rng_t *r, rules_try_t *t)
{
    static refilled_t s;
    bool ok = true;

    s = (refilled_t){ .w = { { .wide = true, .set = set_refilled },
        { .wide = true, .set = set_refilled } }, .spawns = REFILLED_SPAWNS };
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = (!plan_open(&s.w[i]) && load(&s, i, false))
            || kept_fail(t, "no world: %s", plan_heard.error);
    fill_block(&s);
    for (uint32_t i = 0; ok && i < REFILLED_TURNS; i++)
        ok = step(&s, r, t);
    plan_close(&s.w[0]);
    plan_close(&s.w[1]);
    return (ok);
}
