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
** same sums after each: docs/extern/bridge.h.md, *bridge_checksum*. A reload
** of the other module in both gives 1 more sparse set, and some worlds are
** 2^29 ticks old or more at the image.
** In 1 of 2 worlds, a system walks the smaller of 2 sets, and an image tells if
** it had a row at the stop. Its module then has work at each barrier.
** The observer spawns and attaches nothing. The next frame shows each of these
** entities, also when the module is stopped, and an edit then destroys it.
*/
constexpr uint32_t HALTED_ROUNDS = 8;
constexpr uint32_t HALTED_IDS = 6;
constexpr uint32_t HALTED_WORLDS = 6;
constexpr uint32_t HALTED_MADE = 16;
constexpr uint32_t HALTED_TYPES = 3;

static const char FIRST[] = "pa:one@0.1.0";
static const char SECOND[] = "pb:two@0.1.0";
static const char *const GRANTS[HALTED_TYPES] = { "pa:T0", "pa:T1",
    "pa:T2" };

typedef struct {
    plan_world_t w[2];
    uint64_t ids[2][HALTED_IDS];
    uint64_t made[HALTED_MADE];
    uint32_t count;
    uint32_t heard;
    uint32_t ran;
    int64_t failures;
    bool leads;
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

/* Loads the second module, or reloads it with 1 type more. */
static bool load_second(halted_t *s, uint32_t i, bool again)
{
    const plan_module_t m = { .identity = SECOND, .file = i ? "planned-four"
        : "planned-two", .grants = GRANTS, .grant_count = HALTED_TYPES,
        .reload = again };
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "t 1 2 4 4 pa:T1 { uint32_t v; }");
    plan_add(&p, "t 1 2 4 4 pa:T2 { uint32_t v; }");
    if (again)
        plan_add(&p, "t 1 2 4 4 pb:N { uint32_t v; }");
    return (!plan_load(&s->w[i], &p, &m));
}

static bool open_world(halted_t *s, uint32_t i, rules_try_t *t)
{
    const plan_module_t a = { .identity = FIRST, .file = i ? "planned-three"
        : "planned", .failures = s->failures };
    plan_t p = {};

    s->w[i] = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 1 4 4 pa:T0 { uint32_t v; }");
    plan_add(&p, "t 1 2 4 4 pa:T1 { uint32_t v; }");
    plan_add(&p, "t 1 2 4 4 pa:T2 { uint32_t v; }");
    plan_add(&p, "s update 0.1.1 - -");
    if (s->leads)
        plan_add(&p, "s update 1.1.1,2.1.1 - -");
    plan_add(&p, "o %u 0.1.1 - - -", (uint32_t)(BRIDGE_ON_ATTACH
        | BRIDGE_ON_LEAVE));
    add_answers(&p, 0, s->ran);
    add_answers(&p, 1, s->heard);
    for (uint32_t run = 1; run <= HALTED_ROUNDS; run++)
        plan_add(&p, "c 2 %u 0,0,0,0", run);
    if (plan_open(&s->w[i]) || plan_load(&s->w[i], &p, &a))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    return ((load_second(s, i, false) && !bridge_spawn(s->w[i].h.w,
        SECOND, s->ids[i], HALTED_IDS)) || kept_fail(t, "no world: %s",
        plan_heard.error));
}

/* The ids that the observer said in this frame, each 1 time. */
static void hear_made(halted_t *s)
{
    const plan_record_t *k = plan_heard.r;
    uint32_t n;
    uint64_t id;

    s->count = 0;
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        id = (uint64_t)k[i].arg[0] << 32 | k[i].arg[1];
        for (n = 0; n < s->count && s->made[n] != id; n++)
            continue;
        if (!strcmp(k[i].text, "made") && n == s->count && n < HALTED_MADE)
            s->made[s->count++] = id;
    }
}

/* The entities of the frame before are in each world, or are gone. */
static bool judge_made(const halted_t *s, uint32_t worlds, bool there,
    rules_try_t *t)
{
    const uint32_t type = plan_find_type(s->w[0].h.w, GRANTS[0]);
    uint32_t v = 0;

    for (uint32_t i = 0; i < worlds; i++)
        for (uint32_t k = 0; k < s->count; k++)
            if ((bridge_read_value(s->w[i].h.w, s->made[k], type,
                (bridge_buffer_t){ &v, sizeof(v) }) != BRIDGE_READ_DEAD)
                != there)
                return (kept_fail(t, "world %u: the entity %llx of the "
                    "observer is %s", i, (unsigned long long)s->made[k],
                    there ? "not there" : "still there"));
    return (true);
}

/* Destroys the entities of the frame before, which each world shows. */
static bool destroy_made(halted_t *s, uint32_t worlds, rules_try_t *t)
{
    bridge_edit_t e[HALTED_MADE];

    for (uint32_t k = 0; k < s->count; k++)
        e[k] = (bridge_edit_t){ BRIDGE_EDIT_DESTROY, 0, s->made[k],
            nullptr };
    if (!judge_made(s, worlds, true, t))
        return (false);
    for (uint32_t i = 0; s->count && i < worlds; i++)
        if (bridge_write(s->w[i].h.w, SECOND, e, s->count))
            return (kept_fail(t, "no destroy: %s", plan_heard.error));
    return (judge_made(s, worlds, false, t));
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
            GRANTS[rules_below(r, HALTED_TYPES)]), s->ids[0][rules_below(r,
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
    const bool is = plan_is_stopped(s->w[0].h.w, FIRST);

    *stopped += is;
    return (is || (s->heard >= HALTED_ROUNDS && s->ran >= HALTED_ROUNDS));
}

static bool judge_sums(const halted_t *s, uint32_t round, rules_try_t *t)
{
    uint64_t sums[2] = {};

    return ((!bridge_checksum(s->w[0].h.w, &sums[0])
        && !bridge_checksum(s->w[1].h.w, &sums[1]) && sums[0] == sums[1])
        || kept_fail(t, "the sums differ after the round %u: the observer "
            "fails at %u, the system at %u", round, s->heard, s->ran));
}

/* The round that the peer joins after, and that of the reload of both. */
static bool try_round(halted_t *s, rules_rng_t *r, const uint32_t at[2],
    uint32_t round, rules_try_t *t)
{
    static uint32_t stopped;
    static bool joined;
    bool ok;

    joined = joined && round;
    plan_forget();
    ok = play(s, r, 1 + joined) || kept_fail(t, "round %u: %s", round,
        plan_heard.error);
    ok = ok && destroy_made(s, 1 + joined, t);
    hear_made(s);
    if (ok && !joined && round >= at[0] && can_join(s, &stopped)) {
        ok = join(s, t);
        joined = true;
    }
    if (ok && joined && round >= at[1])
        ok = (load_second(s, 0, true) && load_second(s, 1, true))
            || kept_fail(t, "no reload: %s", plan_heard.error);
    rules_need("an image with a stopped module", stopped);
    return (ok && (!joined || judge_sums(s, round, t)));
}

static bool try_world(halted_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t at[2] = { rules_below(r, HALTED_ROUNDS - 1),
        rules_below(r, HALTED_ROUNDS) };
    const uint32_t tick = (2u + rules_below(r, 3)) << 29;
    bool ok = open_world(s, 0, t) && open_world(s, 1, t);

    if (ok && rules_below(r, 2))
        ok = kept_pass(&s->w[0], tick + rules_below(r, 1000), t);
    for (uint32_t i = 0; ok && i < HALTED_ROUNDS; i++)
        ok = try_round(s, r, at, i, t);
    plan_close(&s->w[0]);
    plan_close(&s->w[1]);
    return (ok);
}

bool rules_halted(rules_try_t *t)
{
    static halted_t s;
    rules_rng_t r = { t->seed ^ 0x1f83d9ab5be0cd19ull };
    bool ok = true;

    inputs_run_once(true);
    for (uint32_t i = 0; ok && i < HALTED_WORLDS; i++) {
        s = (halted_t){ .heard = i ? rules_below(&r, 5) : HALTED_ROUNDS,
            .ran = !i || rules_below(&r, 2) ? HALTED_ROUNDS
                : rules_below(&r, 5),
            .failures = 1 + rules_below(&r, 2), .leads = i % 2 };
        ok = try_world(&s, &r, t);
    }
    return (ok);
}
