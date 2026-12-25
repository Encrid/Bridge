/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** An observer and a system of a module fail at drawn runs, and Bridge stops
** the module there, or neither fails. A peer takes an image after a drawn
** frame, but not before that stop, since no image holds how often a module
** ran. From then on both worlds get the same edits and frames, and have the
** same sums after each: docs/extern/bridge.h.md, *bridge_checksum*.
*/
constexpr uint32_t HALTED_ROUNDS = 8;
constexpr uint32_t HALTED_IDS = 6;
constexpr uint32_t HALTED_WORLDS = 6;

static const char FIRST[] = "pa:one@0.1.0";
static const char SECOND[] = "pb:two@0.1.0";
static const char *const GRANTS[2] = { "pa:T0", "pa:T1" };

typedef struct {
    plan_world_t w[2];
    uint64_t ids[2][HALTED_IDS];
    uint32_t heard;
    uint32_t ran;
    int64_t failures;
} halted_t;

/* The answers of a run list: 1 failure at the run k, and none before it. */
static void add_answers(plan_t *p, uint32_t kind, uint32_t k)
{
    char line[PLAN_LINE] = "";

    for (uint32_t i = 0; i < k; i++)
        strcat(line, "0,");
    if (k < HALTED_ROUNDS)
        plan_add(p, "r %u 0 %s1", kind, line);
}

static bool open_world(halted_t *s, uint32_t i, rules_try_t *t)
{
    const plan_module_t a = { .identity = FIRST, .file = i ? "planned-three"
        : "planned", .failures = s->failures };
    const plan_module_t b = { .identity = SECOND, .file = i ? "planned-four"
        : "planned-two", .grants = GRANTS, .grant_count = 2 };
    plan_t p = {};

    s->w[i] = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "t 1 2 4 4 pa:T1 { uint32_t v; }");
    plan_add(&p, "s update 0.1.1 - -");
    plan_add(&p, "o %u 0.1.1 - - -", (uint32_t)(BRIDGE_ON_ATTACH
        | BRIDGE_ON_LEAVE));
    add_answers(&p, 0, s->ran);
    add_answers(&p, 1, s->heard);
    if (plan_open(&s->w[i]) || plan_load(&s->w[i], &p, &a))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    p.count = 2;
    return ((!plan_load(&s->w[i], &p, &b) && !bridge_spawn(s->w[i].h.w,
        SECOND, s->ids[i], HALTED_IDS)) || kept_fail(t, "no world: %s",
        plan_heard.error));
}

/* The same edits in each world that takes part. */
static bool play(halted_t *s, rules_rng_t *r, uint32_t worlds)
{
    bridge_edit_t e[3];
    uint32_t value[3];
    bool ok = true;

    for (uint32_t k = 0; k < 3; k++) {
        value[k] = rules_below(r, 1000);
        e[k] = (bridge_edit_t){ rules_below(r, 3) ? BRIDGE_EDIT_ATTACH
            : BRIDGE_EDIT_DETACH, plan_find_type(s->w[0].h.w,
            GRANTS[rules_below(r, 2)]), s->ids[0][rules_below(r,
            HALTED_IDS)], nullptr };
        if (e[k].kind == BRIDGE_EDIT_ATTACH)
            e[k].value = &value[k];
    }
    for (uint32_t i = 0; ok && i < worlds; i++)
        ok = !bridge_write(s->w[i].h.w, SECOND, e, 3)
            && !bridge_run_phase(s->w[i].h.w, "update");
    return (ok);
}

static bool join(halted_t *s, rules_try_t *t)
{
    rules_bytes_t b = rules_take(s->w[0].h.w, -1);
    const bool ok = !bridge_apply_image(s->w[1].h.w, b.at, (uint64_t)b.len);

    free(b.at);
    return (ok || kept_fail(t, "no image: %s", plan_heard.error));
}

static bool can_join(const halted_t *s, uint32_t *stopped)
{
    bridge_module_info_t at[2] = {};
    const bool is = bridge_list_modules(s->w[0].h.w, at, 2) == 2
        && at[0].state == BRIDGE_STOPPED;

    *stopped += is;
    return (is || (s->heard >= HALTED_ROUNDS && s->ran >= HALTED_ROUNDS));
}

static bool try_world(halted_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t joins = rules_below(r, HALTED_ROUNDS - 1);
    static uint32_t stopped;
    uint64_t sums[2] = {};
    bool joined = false;
    bool ok = open_world(s, 0, t) && open_world(s, 1, t);

    for (uint32_t i = 0; ok && i < HALTED_ROUNDS; i++) {
        ok = play(s, r, 1 + joined) || kept_fail(t, "round %u: %s", i,
            plan_heard.error);
        if (ok && !joined && i >= joins && can_join(s, &stopped)) {
            ok = join(s, t);
            joined = true;
        }
        if (ok && joined && (bridge_checksum(s->w[0].h.w, &sums[0])
            || bridge_checksum(s->w[1].h.w, &sums[1]) || sums[0] != sums[1]))
            ok = kept_fail(t, "the sums differ after the round %u: "
                "the observer fails at %u, the system at %u", i, s->heard, s->ran);
    }
    rules_need("an image with a stopped module", stopped);
    plan_close(&s->w[0]);
    plan_close(&s->w[1]);
    return (ok);
}

bool rules_halted(rules_try_t *t)
{
    static halted_t s;
    rules_rng_t r = { t->seed ^ 0x1f83d9ab5be0cd19ull };
    bool ok = true;

    for (uint32_t i = 0; ok && i < HALTED_WORLDS; i++) {
        s = (halted_t){ .heard = i ? rules_below(&r, 5) : HALTED_ROUNDS,
            .ran = !i || rules_below(&r, 2) ? HALTED_ROUNDS
                : rules_below(&r, 5),
            .failures = 1 + rules_below(&r, 2) };
        ok = try_world(&s, &r, t);
    }
    return (ok);
}
