/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_answers.h"
#include "rules_kept.h"

constexpr uint32_t ANSWERS_STEPS = 40;

const char *const ANSWERS_ID[ANSWERS_MODULES] = { "pa:one@0.1.0",
    "pb:two@0.1.0" };

static const char THIRD[] = "pc:three@0.1.0";
static const char *const FAR[1] = { "pc:U" };

static const char *const PHASES[2] = { "update", "present" };

/* A module with 1 to 3 systems and 0 to 2 observers of its own type. */
static void draw_module(answers_module_t *m, bool third, rules_rng_t *r)
{
    const uint32_t systems = 1 + rules_below(r, ANSWERS_SYSTEMS);
    const uint32_t rest = 1 + rules_below(r, 4);

    m->count = systems + rules_below(r, 3);
    m->most = rules_below(r, 4) ? 1 + (int64_t)rules_below(r, 3)
        : BRIDGE_NO_LIMIT;
    m->fails = rules_below(r, 2);
    for (uint32_t i = 0; i < m->count; i++) {
        answers_agent_t *a = &m->a[i];

        *a = (answers_agent_t){ .observer = i >= systems,
            .place = i < systems ? i : i - systems,
            .phase = rules_below(r, 2),
            .turns = 1 + rules_below(r, ANSWERS_TURNS) };
        for (uint32_t k = 0; k < a->turns; k++)
            a->what[k] = rules_below(r, 5) < rest ? 0 : rules_below(r, 8);
        a->far = third && a->observer && rules_below(r, 2);
    }
}

/* The first system of each module fails at once, and that stops the world. */
static void make_twin(answers_module_t *m)
{
    m->count = 1;
    m->most = 1;
    m->fails = true;
    m->a[0].phase = 0;
    memset(m->a[0].what, 0, sizeof(m->a[0].what));
    m->a[0].what[0] = 1;
}

static void write_plan(const answers_module_t *m, uint32_t which, bool third,
    plan_t *p)
{
    char list[48];
    int at;

    p->count = 0;
    plan_add(p, "t 129 1 4 4 %s:T0 { uint32_t v; }", which ? "pb" : "pa");
    if (third)
        plan_add(p, "f pc:U 4");
    if (m->attaches)
        plan_add(p, "c 6 1 0,0,0,0,2,1,0,0");
    for (uint32_t i = 0; i < m->count; i++) {
        const answers_agent_t *a = &m->a[i];

        if (a->far)
            plan_add(p, "o %u 1.1.1 - - -", (uint32_t)BRIDGE_ON_LEAVE);
        else if (a->observer)
            plan_add(p, "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_ATTACH);
        else
            plan_add(p, "s %s 0.1.1 - -", PHASES[a->phase]);
        at = 0;
        for (uint32_t k = 0; k < a->turns; k++)
            at += snprintf(list + at, sizeof(list) - (size_t)at, "%s%u",
                k ? "," : "", a->what[k]);
        plan_add(p, "r %u %u %s", a->observer ? 1u : 0u, a->place, list);
    }
}

static bool is_judged(const plan_record_t *k)
{
    static const char *const STARTS[5] = { "system '", "observer '",
        "the world has stopped: ", "the world runs again: ", "module '" };

    for (uint32_t i = 0; i < 5; i++)
        if (!strncmp(k->text, STARTS[i], strlen(STARTS[i])))
            return (i < 4 || strstr(k->text, " is stopped: "));
    return (false);
}

/*
** A record of an answer names the system or the observer that gave it, and no
** other record names one. Each has the count of the barriers that ended.
*/
static bool has_source(const answers_model_t *x, const plan_record_t *k)
{
    const char *name = strchr(k->text, '\'');
    const bool one = !strncmp(k->text, "system '", 8)
        || !strncmp(k->text, "observer '", 10);
    const size_t len = one ? strcspn(name + 1, "'") : 0;

    return (strlen(k->system) == len && (!one || !memcmp(k->system, name + 1,
        len)) && k->barriers == k->ended - x->ended);
}

/* The sink got the records of the model, in their order, and no other. */
static bool judge_said(const answers_model_t *x, rules_try_t *t)
{
    uint32_t at = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (!is_judged(&plan_heard.r[i]))
            continue;
        if (at == x->said_count || strcmp(plan_heard.r[i].text, x->said[at]))
            return (kept_fail(t, "record %u is \"%s\", and the model says "
                "\"%s\"", at, plan_heard.r[i].text, at == x->said_count
                ? "" : x->said[at]));
        if (!has_source(x, &plan_heard.r[i]))
            return (kept_fail(t, "record %u, \"%s\", is of the system '%s' at "
                "barrier %u, and %u ended", at, plan_heard.r[i].text,
                plan_heard.r[i].system, plan_heard.r[i].barriers,
                plan_heard.r[i].ended - x->ended));
        at++;
    }
    return (at == x->said_count || kept_fail(t, "%u records came, and the "
        "next one of the model is \"%s\"", at, x->said[at]));
}

/* The profile has the runs of each system since its module loaded. */
static bool judge_calls(const plan_world_t *w, const answers_model_t *x,
    rules_try_t *t)
{
    bridge_profile_row_t rows[ANSWERS_MODULES * ANSWERS_AGENTS];
    const int got = bridge_profile(w->h.w, rows, ANSWERS_MODULES
        * ANSWERS_AGENTS);
    int at = 0;

    for (uint32_t i = 0; i < ANSWERS_MODULES; i++) {
        const answers_module_t *m = &x->m[x->order[i]];

        for (uint32_t k = 0; k < m->count; k++, at++)
            if (at >= got || rows[at].calls != (w->profile ? m->a[k].calls
                : 0) || rows[at].nanos)
                return (kept_fail(t, "row %d of the profile has %llu calls, "
                    "and the model %llu", at, at < got
                    ? (unsigned long long)rows[at].calls : 0,
                    (unsigned long long)m->a[k].calls));
    }
    return (at == got || kept_fail(t, "the profile has %d rows, and the "
        "model %d", got, at));
}

/*
** A reload tells the counts that are still held, then lets a world run that
** the module stopped. Its last barrier runs the observers of what its init
** attached: one that stops the world then does not undo the reload.
*/
static bool load(plan_world_t *w, answers_model_t *x, uint32_t which,
    bool again, rules_rng_t *r, rules_try_t *t)
{
    static const char *const FILES[2] = { "planned", "planned-two" };
    plan_module_t m = { .identity = ANSWERS_ID[which], .file = FILES[which],
        .grants = FAR, .grant_count = 1, .reload = again };
    plan_t p;

    if (again) {
        answers_flush(x, &x->m[which]);
        answers_repair(x, which, "is back");
        x->order[0] = !which;
        x->order[1] = which;
    }
    x->m[which] = (answers_module_t){};
    draw_module(&x->m[which], x->third, r);
    if (x->twins && !again)
        make_twin(&x->m[which]);
    x->m[which].attaches = again && rules_below(r, 2);
    write_plan(&x->m[which], which, x->third, &p);
    m.failures = x->m[which].most;
    m.fails = x->m[which].fails;
    if (plan_load(w, &p, &m))
        return (kept_fail(t, "no load of %s: %s", ANSWERS_ID[which],
            plan_heard.error));
    if (x->m[which].attaches)
        answers_hear(x, which);
    x->stopped_late += x->m[which].attaches && x->world_stopped;
    return (true);
}

/* A stopped world refuses a phase, and each call for another module. */
static bool refuse(plan_world_t *w, answers_model_t *x, uint32_t which,
    rules_try_t *t)
{
    plan_module_t m = { .identity = ANSWERS_ID[!x->holder],
        .file = x->holder ? "planned" : "planned-two", .reload = true };
    const plan_t p = {};
    int got;

    if (which == 0)
        got = bridge_run_phase(w->h.w, "update");
    else if (which == 1)
        got = plan_load(w, &p, &m);
    else if (which == 2)
        got = bridge_unload(w->h.w, m.identity);
    else
        got = bridge_set_order(w->h.w, nullptr, 0);
    answers_refuse(x);
    return (got == 1 || kept_fail(t, "the stopped world gives %d", got));
}

/* The host attaches the type of a module to a new entity. */
static bool attach(plan_world_t *w, answers_model_t *x, uint32_t which,
    rules_try_t *t)
{
    static const uint32_t zero;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &zero };

    if (x->m[which].stopped)
        return (true);
    e.type = plan_find_type(w->h.w, which ? "pb:T0" : "pa:T0");
    if (bridge_spawn(w->h.w, ANSWERS_ID[which], &e.id, 1)
        || bridge_write(w->h.w, ANSWERS_ID[which], &e, 1))
        return (kept_fail(t, "no attach: %s", plan_heard.error));
    answers_hear(x, which);
    return (true);
}

/* The third module comes first, with 1 entity of its type. */
static bool load_third(plan_world_t *w, answers_model_t *x, rules_try_t *t)
{
    static const uint32_t zero;
    const plan_module_t m = { .identity = THIRD, .file = "planned-three" };
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &zero };
    plan_t p = {};

    x->third = true;
    plan_add(&p, "t 1 1 4 4 pc:U { uint32_t v; }");
    if (plan_load(w, &p, &m))
        return (kept_fail(t, "no third module: %s", plan_heard.error));
    e.type = plan_find_type(w->h.w, "pc:U");
    return ((!bridge_spawn(w->h.w, THIRD, &e.id, 1)
        && !bridge_write(w->h.w, THIRD, &e, 1)) || kept_fail(t,
            "no entity: %s", plan_heard.error));
}

/* The last barrier of an unload can stop the world, and the module is gone. */
static bool unload_third(plan_world_t *w, answers_model_t *x, rules_try_t *t)
{
    answers_hear_gone(x);
    x->gone_late += x->world_stopped;
    return (!bridge_unload(w->h.w, THIRD) || kept_fail(t, "no unload: %s",
        plan_heard.error));
}

/* Time goes on by 0, or to the end of the gap, or to just before it. */
static void pass_time(const answers_model_t *x, rules_rng_t *r)
{
    const uint64_t gap = x->gap == BRIDGE_NONE ? 1'000'000
        : (uint64_t)x->gap * 1'000'000u;
    const uint64_t by[4] = { 0, gap, gap - 1, 1 };

    answers_advance(by[rules_below(r, 4)]);
}

/*
** The host learns of a stop at the call that made it, from the record that
** judge_said holds, and at the next run of a phase, which gives 1 with the
** same text.
*/
static bool ask_stop(plan_world_t *w, answers_model_t *x, rules_try_t *t)
{
    int got;

    if (!x->world_stopped)
        return (true);
    plan_forget();
    x->said_count = 0;
    answers_refuse(x);
    got = bridge_run_phase(w->h.w, PHASES[x->holder]);
    return ((got == 1 || kept_fail(t, "a phase of a stopped world gives %d",
        got)) && judge_said(x, t));
}

static bool run(plan_world_t *w, answers_model_t *x, uint32_t phase,
    rules_try_t *t)
{
    int want;
    int got;

    answers_run(x, phase);
    want = answers_result(x);
    got = bridge_run_phase(w->h.w, PHASES[phase]);
    return (got == want || kept_fail(t, "the phase gives %d, and the model "
        "%d: %s", got, want, plan_heard.error));
}

static bool step(plan_world_t *w, answers_model_t *x, rules_rng_t *r,
    rules_try_t *t)
{
    const uint32_t what = rules_below(r, 12);
    const uint32_t phase = rules_below(r, 2);
    bool ok = true;

    plan_forget();
    x->said_count = 0;
    pass_time(x, r);
    if (x->world_stopped)
        ok = what < 8 ? refuse(w, x, what / 2, t) : load(w, x, x->holder,
            true, r, t);
    else if (x->third && rules_below(r, 8) == 0)
        ok = unload_third(w, x, t);
    else if (what == 0)
        ok = load(w, x, phase, true, r, t);
    else if (what < 4)
        ok = attach(w, x, phase, t);
    else
        ok = run(w, x, phase, t);
    return (ok && judge_said(x, t) && ask_stop(w, x, t)
        && judge_calls(w, x, t));
}

/* The end of the world tells each count that is still held, 1 time. */
static bool judge_end(answers_model_t *x, rules_try_t *t)
{
    x->said_count = 0;
    for (uint32_t i = 0; i < ANSWERS_MODULES; i++)
        answers_flush(x, &x->m[x->order[i]]);
    for (uint32_t i = 0; i < x->said_count; i++)
        if (!plan_said(x->said[i]))
            return (kept_fail(t, "the end of the world does not say \"%s\"",
                x->said[i]));
    return (true);
}

/*
** An unload of the module that stopped the world lets it run without it, if
** the other one did not stop too.
*/
static bool leave(plan_world_t *w, answers_model_t *x, rules_try_t *t)
{
    const uint32_t which = x->holder;

    if (!x->world_stopped)
        return (true);
    plan_forget();
    x->said_count = 0;
    answers_repair(x, which, "is unloaded, and it goes on without it");
    x->left_again += x->world_stopped;
    answers_flush(x, &x->m[which]);
    if (bridge_unload(w->h.w, ANSWERS_ID[which]))
        return (kept_fail(t, "no unload: %s", plan_heard.error));
    x->m[which] = (answers_module_t){};
    if (!judge_said(x, t) || !ask_stop(w, x, t))
        return (false);
    if (x->world_stopped)
        return (true);
    plan_forget();
    x->said_count = 0;
    return (run(w, x, 0, t) && judge_said(x, t) && ask_stop(w, x, t));
}

/*
** The answers of the systems and the observers make records, counts, a stop
** and the answer of the phase: docs/extern/bridge.h.md, *Failures* and
** *bridge_run_phase*.
*/
bool rules_answers(rules_try_t *t)
{
    static answers_model_t x;
    static plan_world_t w;
    static uint32_t again;
    static uint32_t late;
    static uint32_t gone;
    static uint32_t left;
    rules_rng_t r = { t->seed ^ 0x5be0cd19137e2179ull };
    bool ok;

    answers_start();
    plan_room.leaves = true;
    x = (answers_model_t){ .order = { 0, 1 }, .gap = rules_below(&r, 3)
        ? 1 + (int64_t)rules_below(&r, 50) : BRIDGE_NONE };
    x.twins = rules_below(&r, 4) == 0;
    x.ended = plan_ended;
    /* A world counts the failures of its modules, also those of a run more. */
    inputs_run_once(true);
    w = (plan_world_t){ .clock = answers_clock, .gap = x.gap,
        .profile = rules_below(&r, 2) != 0 };
    ok = !plan_open(&w) && load_third(&w, &x, t) && load(&w, &x, 0, false, &r, t)
        && load(&w, &x, 1, false, &r, t);
    if (x.twins && t->seed % 3 == 0)
        ok = ok && run(&w, &x, 0, t);
    else
        for (uint32_t i = 0; ok && i < ANSWERS_STEPS; i++)
            ok = step(&w, &x, &r, t);
    rules_need("a world that stops again for the other module", again +=
        x.held_again);
    rules_need("a reload whose last barrier stops the world", late +=
        x.stopped_late);
    rules_need("an unload whose last barrier stops the world", gone +=
        x.gone_late);
    ok = ok && leave(&w, &x, t);
    rules_need("an unload after which the other module still stops the world",
        left += x.left_again);
    plan_forget();
    plan_close(&w);
    printf("answers: seed %llu: %u failures, %s\n",
        (unsigned long long)t->seed, x.failed, x.world_stopped
        ? "the world stopped" : "the world ran to the end");
    return (ok && judge_end(&x, t));
}
