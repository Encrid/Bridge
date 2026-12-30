/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** A module is loaded, reloaded and unloaded in a random order. Each call of
** its init, reload and shutdown ends well, with a status, with a refused
** entry, or with both. A new instance is also dropped after a good first
** call, for a loss that is none. The model gives the row of the lines and
** the errors of each step, by *bridge_load*, *bridge_reload* and
** *bridge_unload* of docs/extern/bridge.h.md: each instance ends 1 time, if
** its first call ended well, and while its entities hold their values. A
** change of a shutdown applies, but for an instance that is dropped. A phase
** follows only some spawns of the host, so a barrier alone hands the id out.
** The module that the host spawns as has a system in some worlds only. In the
** others, the spawn is all that it does.
*/
constexpr uint32_t LIVES_STEPS = 20;
constexpr uint32_t LIVES_LINES = 8;
constexpr char LIVES_ME[] = "pa:one@0.1.0";
constexpr char LIVES_OTHER[] = "pb:two@0.1.0";

enum lives_ends : uint32_t { ENDS_WELL, ENDS_STATUS, ENDS_REFUSED,
    ENDS_BOTH };
enum lives_state { IS_GONE, IS_RUNNING, IS_STOPPED };

/* An instance: how it ends, and the entity that its shutdown destroys. */
typedef struct {
    uint32_t token;
    uint32_t first;
    uint32_t last;
    bool dropped;
    uint64_t doomed;
} lives_one_t;

typedef struct {
    plan_world_t w;
    enum lives_state is;
    lives_one_t old;
    lives_one_t fresh;
    char want[LIVES_LINES][256];
    uint32_t count;
} lives_t;

static void want(lives_t *s, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vsnprintf(s->want[s->count++ % LIVES_LINES], sizeof(s->want[0]), format,
        args);
    va_end(args);
}

static const char *get_reason(uint32_t how, const char *call)
{
    static char text[64];

    if (how >= ENDS_REFUSED)
        return ("destroy: the id 0 is no entity");
    snprintf(text, sizeof(text), "its %s answered 5", call);
    return (text);
}

/* The error of a shutdown comes before the lines that it wrote. */
static void want_end(lives_t *s, const lives_one_t *x, uint32_t holders)
{
    if (x->last)
        want(s, "module '%s': %s; its teardown continues", LIVES_ME,
            get_reason(x->last, "shutdown"));
    want(s, "ended %u %u", x->token, holders);
}

static void want_fail(lives_t *s, const char *call, const char *what)
{
    want(s, "began %u 0", s->fresh.token);
    if (!s->fresh.first && !s->fresh.dropped)
        return;
    want(s, "module '%s' %s: %s", LIVES_ME, what, s->fresh.first
        ? get_reason(s->fresh.first, call) : "it accepts the loss of "
        "'pa:Gone', and loses nothing of that name");
    if (!s->fresh.first)
        want_end(s, &s->fresh, 0);
}

static bool is_alive(const lives_t *s, uint64_t id)
{
    const uint32_t type = plan_find_type(s->w.h.w, "pb:T");
    uint32_t v = 0;

    return (bridge_read_value(s->w.h.w, id, type,
        (bridge_buffer_t){ &v, sizeof(v) }) != BRIDGE_READ_DEAD);
}

/* The lines "began" and "ended" with their numbers, and each error. */
static bool read_line(uint32_t i, char *is, size_t len)
{
    const plan_record_t *r = &plan_heard.r[i];
    const bool said = !strcmp(r->text, "began") || !strcmp(r->text, "ended");

    if (said)
        snprintf(is, len, "%s %u %u", r->text, r->arg[0], r->arg[1]);
    else
        snprintf(is, len, "%s", r->text);
    return (said || r->level <= BRIDGE_ERR);
}

static bool judge_lines(const lives_t *s, uint32_t step, rules_try_t *t)
{
    char is[PLAN_LINE + 32];
    uint32_t n = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (!read_line(i, is, sizeof(is)))
            continue;
        if (n == s->count || strcmp(is, s->want[n]))
            return (kept_fail(t, "step %u, line %u is \"%.200s\", not "
                "\"%.200s\"", step, n, is, n < s->count ? s->want[n]
                : "none"));
        n++;
    }
    return (n == s->count || kept_fail(t, "step %u has %u lines, and the "
        "next is \"%s\"", step, n, s->want[n]));
}

static bool judge_state(const lives_t *s, uint32_t step, rules_try_t *t)
{
    bridge_module_info_t at[4];
    const int count = bridge_list_modules(s->w.h.w, at, 4);
    const int more = s->is != IS_GONE;

    if (count != 1 + more || (more && (at[1].state == BRIDGE_RUNNING)
        != (s->is == IS_RUNNING)))
        return (kept_fail(t, "step %u: %d modules, and the module is %s",
            step, count, more ? "in another state" : "gone"));
    return (true);
}

static bool start(lives_t *s, rules_rng_t *r, uint32_t step, rules_try_t *t)
{
    static const char *const GONE[1] = { "pa:Gone" };
    const bool again = s->is != IS_GONE;
    lives_one_t *x = &s->fresh;
    plan_module_t m = { .identity = LIVES_ME, .file = "planned",
        .reload = again };
    plan_t p = {};
    bool fails;
    int got;

    *x = (lives_one_t){ step + 1, rules_below(r, 2) ? 0 : rules_below(r, 4),
        rules_below(r, 2) ? 0 : rules_below(r, 4), rules_below(r, 5) == 0,
        0 };
    if (bridge_spawn(s->w.h.w, LIVES_OTHER, &x->doomed, 1)
        || (rules_below(r, 2) && bridge_run_phase(s->w.h.w, "update")))
        return (kept_fail(t, "no spawn: %s", plan_heard.error));
    if (x->dropped) {
        m.losses = GONE;
        m.loss_count = 1;
    }
    plan_add(&p, "t %u %u 8 8 pa:Ref { bridge_ref_clear_t to; }",
        BRIDGE_STRUCT, BRIDGE_TABLE);
    plan_add(&p, "z %u %u %u %u %u", x->token, x->first, x->last,
        (uint32_t)x->doomed, (uint32_t)(x->doomed >> 32));
    fails = x->first || x->dropped;
    if (s->is == IS_RUNNING)
        want_end(s, &s->old, 1);
    want_fail(s, again ? "reload" : "init", again ? "was not reloaded"
        : "did not load");
    if (again && fails)
        want(s, "module '%s' is stopped: its reload failed after its old "
            "instance had been shut down. What it declared is kept",
            LIVES_ME);
    plan_forget();
    got = plan_load(&s->w, &p, &m);
    if ((got != 0) != fails)
        return (kept_fail(t, "step %u gives %d: %s", step, got,
            plan_heard.error));
    if (!fails)
        (void)bridge_run_phase(s->w.h.w, "update");
    if (s->is == IS_RUNNING && is_alive(s, s->old.doomed))
        return (kept_fail(t, "step %u: the change of the old shutdown is "
            "lost", step));
    s->is = !fails ? IS_RUNNING : again ? IS_STOPPED : IS_GONE;
    s->old = *x;
    return (is_alive(s, x->doomed) || kept_fail(t, "step %u: a dropped "
        "instance changed the world", step));
}

static bool stop(lives_t *s, uint32_t step, rules_try_t *t)
{
    const bool runs = s->is == IS_RUNNING;

    if (runs)
        want_end(s, &s->old, 1);
    plan_forget();
    if (bridge_unload(s->w.h.w, LIVES_ME))
        return (kept_fail(t, "step %u: no unload: %s", step,
            plan_heard.error));
    s->is = IS_GONE;
    return (!runs || !is_alive(s, s->old.doomed) || kept_fail(t, "step %u: "
        "the change of the shutdown is lost", step));
}

static bool open_world(lives_t *s, rules_rng_t *r, rules_try_t *t)
{
    static uint32_t seen[2];
    const plan_module_t other = { .identity = LIVES_OTHER,
        .file = "planned-two", .spawns = rules_below(r, 2) ? 1 : 64 };
    plan_t p = {};

    s->w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 1 4 4 pb:T { uint32_t v; }");
    if (rules_below(r, 3) == 0)
        plan_add(&p, "s update 0.1.1 - -");
    else
        seen[other.spawns == 1]++;
    rules_need("an idle module with ids for each spawn", seen[0]);
    rules_need("an idle module with 1 id between 2 barriers", seen[1]);
    if (plan_open(&s->w) || plan_load(&s->w, &p, &other))
        return (kept_fail(t, "no world: %s", plan_heard.error));
    return (true);
}

/* The end of the world gives each line 1 time, in any order. */
static bool judge_end(const lives_t *s, rules_try_t *t)
{
    char is[PLAN_LINE + 32];
    uint32_t left = (1u << s->count) - 1;
    uint32_t k;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (!read_line(i, is, sizeof(is)))
            continue;
        for (k = 0; k < s->count; k++)
            if (left >> k & 1 && !strcmp(is, s->want[k]))
                break;
        if (k == s->count)
            return (kept_fail(t, "the end of the world says \"%.200s\"", is));
        left &= ~(1u << k);
    }
    return (!left || kept_fail(t, "the end of the world lacks %#x of its %u "
        "lines", left, s->count));
}

/*
** Two more modules load last, and one of them can go before the world does. The
** end of the world shuts each module that is loaded down 1 time, and none that
** went before: *bridge_destroy* of docs/extern/bridge.h.md. The module tells what
** it kept in its memory, so no other world loads it here.
*/
static bool end_world(lives_t *s, rules_rng_t *r, rules_try_t *t)
{
    static const char *const LAST[2] = { "pc:three@0.1.0", "pd:four@0.1.0" };
    static const char *const FILES[2] = { "planned-three", "planned-four" };
    const uint32_t goes = rules_below(r, 3);
    uint64_t doomed;
    bool ok = true;

    inputs_meet(false);
    for (uint32_t i = 0; ok && i < 2; i++) {
        const plan_module_t m = { .identity = LAST[i], .file = FILES[i] };
        plan_t p = {};

        ok = !bridge_spawn(s->w.h.w, LIVES_OTHER, &doomed, 1);
        plan_add(&p, "t %u %u 8 8 %.2s:Ref { bridge_ref_clear_t to; }",
            BRIDGE_STRUCT, BRIDGE_TABLE, LAST[i]);
        plan_add(&p, "z %u 0 0 %u %u", LIVES_STEPS + 1 + i, (uint32_t)doomed,
            (uint32_t)(doomed >> 32));
        ok = ok && !plan_load(&s->w, &p, &m);
    }
    ok = ok && (goes > 1 || !bridge_unload(s->w.h.w, LAST[goes]));
    if (!ok)
        (void)kept_fail(t, "no more modules: %s", plan_heard.error);
    s->count = 0;
    if (s->is == IS_RUNNING)
        want_end(s, &s->old, 1);
    for (uint32_t i = 0; i < 2; i++)
        if (i != goes)
            want(s, "ended %u 1", LIVES_STEPS + 1 + i);
    plan_forget();
    plan_close(&s->w);
    return (ok && judge_end(s, t));
}

bool rules_lives(rules_try_t *t)
{
    static lives_t s;
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 71 };
    bool ok;

    plan_room.leaves = true;
    memset(&s, 0, sizeof(s));
    ok = open_world(&s, &r, t);
    for (uint32_t i = 0; ok && i < LIVES_STEPS; i++) {
        s.count = 0;
        ok = s.is != IS_GONE && rules_below(&r, 4) == 0 ? stop(&s, i, t)
            : start(&s, &r, i, t);
        ok = ok && judge_lines(&s, i, t) && judge_state(&s, i, t);
    }
    if (ok)
        ok = end_world(&s, &r, t);
    else
        plan_close(&s.w);
    printf("lives: seed %llu: %u steps\n", (unsigned long long)t->seed,
        LIVES_STEPS);
    return (ok);
}
