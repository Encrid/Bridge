/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "rules_kept_handover.h"

static const char *const GRANTS[2] = { "handover:Num",
    "handover:Word" };

static const char *const WHY[HANDOVER_POINTS] = { "missing", "reload",
    "reload", "their module states no order of them", "could not be moved" };

static bool add_module(handover_t *s, const char *identity, const char *file,
    rules_try_t *t)
{
    bridge_artifact_t a;

    host_state_plain(&a, identity, nullptr);
    host_name_module(&a, file);
    a.cfg.spawns = 8;
    a.cfg.write = GRANTS;
    a.cfg.write_count = 2;
    return (!bridge_load(s->w.h.w, &a) || kept_fail(t, "no load of %s: %s",
        file, plan_heard.error));
}

/*
** The observer of the adder heard the messages of the `shutdown`, 1 to count,
** and then 1 of its own system in each frame, all in order and once.
*/
static bool judge_words(uint32_t count, uint32_t frame, const char *when,
    rules_try_t *t)
{
    const plan_record_t *k = plan_heard.r;
    const uint32_t all = count + !!frame;
    uint32_t heard = 0;
    uint32_t n;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (strcmp(k[i].text, "word"))
            continue;
        heard++;
        n = heard > count ? 0 : heard;
        if (heard > all || k[i].arg[0] != n || k[i].arg[1] != (n ? 0 : frame))
            return (kept_fail(t, "%s: message %u of %u is %u of frame %u",
                when, heard, all, k[i].arg[0], k[i].arg[1]));
    }
    return (heard == all || kept_fail(t, "%s: %u messages heard, not %u",
        when, heard, all));
}

/* The module is stopped, and no other: *bridge_reload*. */
static bool judge_states(const handover_t *s, rules_try_t *t)
{
    bridge_module_info_t rows[4] = {};
    const int count = bridge_list_modules(s->w.h.w, rows, 4);
    bool stopped;

    for (int i = 0; i < count; i++) {
        stopped = !strncmp(rows[i].identity, "handover:handover@", 18);
        if (rows[i].state != (stopped ? BRIDGE_STOPPED : BRIDGE_RUNNING))
            return (kept_fail(t, "'%s' has the state %d", rows[i].identity,
                (int)rows[i].state));
    }
    return (count == 2 || kept_fail(t, "%d modules, not 2", count));
}

/*
** The point where the reload fails: the file is missing, `reload` fails at
** its start or its end, the schedule has 2 systems with no order, or the
** rows find no room where they are to go. At the last 2 the new instance shuts
** down too, and nothing that it changes counts, so it changes nothing.
*/
static bool fail(handover_t *s, rules_rng_t *r, rules_try_t *t)
{
    const uint32_t point = rules_below(r, HANDOVER_POINTS);
    const uint32_t sent = (uint32_t)s->given[HANDOVER_SENT];

    s->given[HANDOVER_SENT] = 0;
    s->given[HANDOVER_GROWN] = 0;
    s->given[HANDOVER_DOOMED] = 0;
    s->given[HANDOVER_FAILS] = point;
    s->missing = point == HANDOVER_NEVER;
    if (!handover_load(s, true))
        return (kept_fail(t, "the reload that fails at %u worked", point));
    if (!plan_said(WHY[point]))
        return (kept_fail(t, "the reload failed at %u with: %s", point,
            plan_heard.error));
    if (!judge_words(sent, 0, "the failed reload", t))
        return (false);
    handover_learn(s, false);
    s->given[HANDOVER_FAILS] = HANDOVER_NEVER;
    s->missing = false;
    return (judge_states(s, t)
        && handover_judge(s, 0, "the failed reload", t));
}

/*
** A module that loads now, or after a frame, gets ids, and none that another
** one took. An image of the failed reload and a delta since it are whole.
*/
static bool play(handover_t *s, bool late, rules_try_t *t)
{
    for (uint32_t frame = 1; frame < 3; frame++) {
        if (frame == 1u + late && !add_module(s, "test:ok@0.1.0", "ok", t))
            return (false);
        handover_note(s);
        plan_forget();
        if (bridge_run_phase(s->w.h.w, "update"))
            return (kept_fail(t, "a phase failed: %s", plan_heard.error));
        if (!judge_words(0, frame, "a phase after it", t)
            || !handover_judge(s, frame, "a phase after it", t)
            || !handover_retake(s, "a phase after it", t))
            return (false);
    }
    return (true);
}

/* A stopped world takes only the call that repairs it. */
static bool go_on(handover_t *s, bool late, rules_try_t *t)
{
    if (s->fatal && !bridge_run_phase(s->w.h.w, "update"))
        return (kept_fail(t, "a stopped world runs a phase"));
    if (!s->fatal && !play(s, late, t))
        return (false);
    plan_forget();
    if (handover_load(s, true))
        return (kept_fail(t, "no reload after it: %s", plan_heard.error));
    if (!judge_words(0, 0, "the reload after it", t))
        return (false);
    handover_learn(s, true);
    return (handover_judge(s, s->fatal ? 0 : 2, "the reload after it", t)
        && handover_retake(s, "the reload after it", t));
}

/*
** On a backend that holds 1 instance, the old one shuts down before the new
** one starts. A reload that fails then stops the module, and keeps what it
** declared. What the `shutdown` did stays, and an observer hears it in that
** call. The other module writes on, unless the failure stops the world. A
** later reload brings the module back: *bridge_reload* in
** docs/extern/bridge.h.md.
*/
bool rules_refail(rules_try_t *t)
{
    static handover_t s;
    rules_rng_t r = { t->seed ^ 0x8ebc6af09c88c6e3ull };
    bool ok;

    plan_room.leaves = true;
    s = (handover_t){ .plain = true, .fatal = !rules_below(&r, 4) };
    s.given[HANDOVER_SENT] = rules_below(&r, 4);
    s.given[HANDOVER_COUNT] = 2 + rules_below(&r, 11);
    s.given[HANDOVER_FIRST] = 1;
    s.given[HANDOVER_GROWN] = 1 + rules_below(&r, 40);
    s.given[HANDOVER_DOOMED] = (rules_next(&r) & rules_next(&r) & 0xffffffff)
        | rules_below(&r, 2);
    if (s.given[HANDOVER_GROWN] < 32)
        s.given[HANDOVER_DOOMED] &= ~(1ll << s.given[HANDOVER_GROWN]);
    s.w.columns = 1 << 17;
    s.w.wide = true;
    ok = (!plan_open(&s.w) && !handover_load(&s, false)) || kept_fail(t,
        "no world: %s", plan_heard.error);
    if (ok)
        handover_learn(&s, false);
    ok = ok && add_module(&s, "adder:adder@0.1.0", "handover-adder", t)
        && fail(&s, &r, t) && go_on(&s, rules_below(&r, 2), t);
    free(s.last.at);
    plan_close(&s.w);
    return (ok);
}
