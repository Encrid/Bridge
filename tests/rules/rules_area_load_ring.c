/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "rules_area_load.h"
#include "rules_plan.h"

/*
** The rule of the log ring: a module's ring holds the largest power of 2 of
** lines that is no more than log_ring / 32. At each drain the host gets the
** first lines that the ring holds, in order, and 1 record that states how many
** lines were dropped, when any were.
*/

constexpr uint32_t RAL_LINES = 100;

enum { RAL_DROPPED, RAL_ALL, RAL_KINDS };

static const char *const KINDS[RAL_KINDS] = { "full rings", "rings with "
    "room" };

static uint32_t get_held(uint32_t room)
{
    uint32_t held = 1;

    while (held * 2 <= room)
        held *= 2;
    return (held);
}

static bool check(const char *id, uint32_t ring, uint32_t frames,
    rules_try_t *t)
{
    uint32_t kept = ring < RAL_LINES ? ring : RAL_LINES;
    uint32_t arg[2] = {};
    char text[96];

    snprintf(text, sizeof(text), "%u log lines were dropped: its ring holds "
        "%u", RAL_LINES - kept, ring);
    if (ral_logs(id, "line", UINT32_MAX, arg) != kept * frames
        || arg[0] != kept - 1)
        return (kept_fail(t, "'%s' of a ring of %u gave %u lines, the last %u, "
            "in %u frames", id, ring, ral_logs(id, "line", 0, nullptr),
            arg[0], frames));
    if (ral_count(id, text) != (kept < RAL_LINES ? frames : 0))
        return (kept_fail(t, "'%s' said '%s' %u times in %u frames", id, text,
            ral_count(id, text), frames));
    if (kept == RAL_LINES && ral_count(id, "log lines were dropped"))
        return (kept_fail(t, "'%s' dropped lines from a ring with room", id));
    return (true);
}

static bool trial(rules_rng_t *r, uint32_t n, rules_try_t *t, uint32_t *seen)
{
    static const char *const ids[2] = { "test:chatty@0.1.0",
        "test:talker@0.1.0" };
    uint32_t rings[2];
    uint32_t frames = 1 + rules_below(r, 3);
    bridge_artifact_t a;
    host_t h;
    bool ok = true;

    ral_init(&h);
    if (!ral_create(&h, t))
        return (false);
    for (uint32_t i = 0; ok && i < 2; i++) {
        rings[i] = 1 + rules_below(r, 127);
        rings[i] = (n + i) % 2 ? 128 + rules_below(r, 40) : rings[i];
        seen[get_held(rings[i]) < RAL_LINES ? RAL_DROPPED : RAL_ALL]++;
        ral_state(&a, ids[i], "chatty");
        a.cfg.log_ring = 32 * rings[i];
        ok = bridge_load(h.w, &a) == 0 || kept_fail(t, "'%s' was refused: %s",
            ids[i], ral_last_error());
    }
    for (uint32_t k = 0; ok && k < frames; k++)
        ok = ral_frame(h.w) == 0 || kept_fail(t, "a frame was refused");
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = check(ids[i], get_held(rings[i]), frames, t);
    ral_close(&h);
    return (ok);
}

static void set_ring(bridge_module_config_t *cfg, void *ud)
{
    cfg->log_ring = *(const uint32_t *)ud * (uint32_t)sizeof(
        bridge_log_record_t);
}

/* Whether the host heard line i of the module, 1 time. */
static bool hears_line(uint32_t i)
{
    uint32_t count = 0;

    for (uint32_t k = 0; k < plan_heard.count && k < PLAN_HEARD; k++)
        count += plan_heard.r[k].arg[0] == 3000 + i;
    return (count == 1);
}

/*
** The first phase sets the head near its end of 32 bits, and the second fills a
** ring with room for an odd count: its lines, and the "ran" of the system. Each
** line gets its own place: docs/intern/block/block_log.c.md, *The log ring*.
*/
static bool try_end(rules_rng_t *r, rules_try_t *t)
{
    static const char ME[] = "test:ringed@0.1.0";
    uint32_t ring = 3 + 2 * rules_below(r, 6);
    uint32_t held = get_held(ring);
    const plan_module_t m = { .identity = ME, .file = "planned",
        .state = set_ring, .ud = &ring };
    plan_world_t w = { .wide = true };
    plan_t p = {};
    bool ok;

    plan_add(&p, "s update - - -");
    for (uint32_t i = 1; i < held; i++)
        plan_add(&p, "j 0,0,6,0,8,0,0,6,0,8");
    plan_add(&p, "j 0,0,256,%u,0", UINT32_MAX - rules_below(r, held - 1));
    ok = (!plan_open(&w) && !plan_load(&w, &p, &m)
        && !bridge_run_phase(w.h.w, "update")) || kept_fail(t, "no ring of %u: "
        "%s", ring, plan_heard.error);
    plan_forget();
    ok = ok && (!bridge_run_phase(w.h.w, "update") || kept_fail(t,
        "no phase: %s", plan_heard.error));
    for (uint32_t i = 1; ok && i < 2 * (held - 1); i += 2)
        ok = hears_line(i) || kept_fail(t, "line %u of a ring of %u does not "
            "come 1 time at the end of the count", i, ring);
    plan_close(&w);
    return (ok);
}

bool rules_ring(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0x2196ull };
    uint32_t seen[RAL_KINDS] = {};
    bool ok = true;

    for (uint32_t n = 0; ok && n < 4; n++)
        ok = trial(&r, n, t, seen) && try_end(&r, t);
    for (uint32_t n = 0; ok && n < 4; n++)
        ok = ral_try_broken(&r, t);
    if (ok)
        ral_reach("ring", t, KINDS, seen, RAL_KINDS);
    return (ok && !t->why[0]);
}
