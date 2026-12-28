/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rules_answers.h"

static uint64_t now = 1;

uint64_t answers_clock([[maybe_unused]] void *ud)
{
    return (now);
}

uint64_t answers_now(void)
{
    return (now);
}

/* The clock of each seed begins at the same time. */
void answers_start(void)
{
    now = 1;
}

void answers_advance(uint64_t nanos)
{
    now += nanos;
}

static void say(answers_model_t *x, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vsnprintf(x->said[x->said_count++ % ANSWERS_SAID], PLAN_LINE, format,
        args);
    va_end(args);
}

static const char *kind_of(const answers_agent_t *a)
{
    return (a->observer ? "observer" : "system");
}

static const char *name_of(const answers_agent_t *a)
{
    static char name[3];

    name[0] = a->observer ? 'o' : 's';
    name[1] = (char)('a' + a->place);
    return (name);
}

/* A failure in the gap after the last record is held, and told later. */
static void say_failed(answers_model_t *x, answers_agent_t *a,
    const char *why)
{
    char held[64] = "";

    x->failed++;
    if (x->gap != BRIDGE_NONE && a->said
        && now - a->said_at < (uint64_t)x->gap * 1'000'000u) {
        a->held++;
        return;
    }
    if (a->held)
        snprintf(held, sizeof(held), ". Held back since the last of these "
            "lines: %u", a->held);
    say(x, "%s '%s' failed: %s%s", kind_of(a), name_of(a), why, held);
    a->said = true;
    a->said_at = now;
    a->held = 0;
}

/* 1 run: tests/modules/planned_answer.c tells what each number does. */
static void run_one(answers_model_t *x, answers_module_t *m,
    answers_agent_t *a)
{
    static char unstated[96];
    const char *const why[8] = { nullptr, "it answered 3", nullptr,
        "it answered 2147483646", "detach names slot 77, which it never "
        "declared", "trapped: the module asked for it", "it answered -5",
        unstated };
    const uint32_t what = a->what[a->run++ % a->turns];

    snprintf(unstated, sizeof(unstated), "%s '%s' may not attach '%s:T0': it "
        "is not among the changes it stated", kind_of(a), name_of(a),
        m == &x->m[0] ? "pa" : "pb");
    a->calls++;
    if (what && what != 2 && (what != 3 || a->observer)) {
        a->failures++;
        if (m->most > 0 && a->failures >= m->most && !m->reached)
            m->reached = a;
        say_failed(x, a, why[what]);
        return;
    }
    a->failures -= a->failures > 0;
    if (what == 3)
        say(x, "system '%s' asks for its phase again", name_of(a));
    if (what == 2)
        say(x, "%s '%s' asks for the end of the run", kind_of(a),
            name_of(a));
    x->again = x->again || what == 3;
    x->end = x->end || what == 2;
}

/* Each count that is still held is told when its module goes. */
void answers_flush(answers_model_t *x, answers_module_t *m)
{
    for (uint32_t i = 0; i < m->count; i++) {
        if (m->a[i].held)
            say(x, "%s '%s' failed. Held back since the last of these "
                "lines: %u", kind_of(&m->a[i]), name_of(&m->a[i]),
                m->a[i].held);
        m->a[i].held = 0;
    }
}

/*
** A barrier stops each module with a system that got to the most, in the
** order of the loads: a reload keeps the place of its module.
*/
static void settle(answers_model_t *x)
{
    for (uint32_t i = 0; i < ANSWERS_MODULES; i++) {
        answers_module_t *m = &x->m[i];

        if (!m->reached || m->stopped)
            continue;
        m->stopped = true;
        answers_flush(x, m);
        say(x, "module '%s' is stopped: its %s '%s' reached its "
            "max_system_failures of %lld", ANSWERS_ID[i],
            kind_of(m->reached), name_of(m->reached), (long long)m->most);
        if (!m->fails || x->world_stopped)
            continue;
        x->world_stopped = true;
        x->holder = i;
        answers_refuse(x);
    }
}

/* What each call says that a stopped world refuses, and the stop itself. */
void answers_refuse(answers_model_t *x)
{
    say(x, "the world has stopped: module '%s' was stopped and its on_error "
        "is fail", ANSWERS_ID[x->holder]);
}

/*
** The module that stopped the world is back, or gone. The world runs, unless
** the other module stopped for good in the meantime.
*/
void answers_repair(answers_model_t *x, uint32_t m, const char *what)
{
    const answers_module_t *other = &x->m[!m];

    if (!x->world_stopped)
        return;
    x->world_stopped = other->stopped && other->fails;
    x->holder = !m;
    x->held_again += x->world_stopped;
    if (x->world_stopped)
        answers_refuse(x);
    else
        say(x, "the world runs again: module '%s' %s", ANSWERS_ID[m], what);
}

void answers_run(answers_model_t *x, uint32_t phase)
{
    for (uint32_t i = 0; i < ANSWERS_MODULES; i++) {
        answers_module_t *m = &x->m[x->order[i]];

        for (uint32_t k = 0; !m->stopped && k < m->count; k++)
            if (!m->a[k].observer && m->a[k].phase == phase)
                run_one(x, m, &m->a[k]);
    }
    settle(x);
}

/* The observers of module m hear an attach of the host at its barrier. */
void answers_hear(answers_model_t *x, uint32_t m)
{
    for (uint32_t k = 0; k < x->m[m].count; k++)
        if (x->m[m].a[k].observer && !x->m[m].a[k].far)
            run_one(x, &x->m[m], &x->m[m].a[k]);
    settle(x);
}

/* The far observers hear the third module go, at the barrier of its unload. */
void answers_hear_gone(answers_model_t *x)
{
    x->third = false;
    for (uint32_t i = 0; i < ANSWERS_MODULES; i++) {
        answers_module_t *m = &x->m[x->order[i]];

        for (uint32_t k = 0; !m->stopped && k < m->count; k++)
            if (m->a[k].far)
                run_one(x, m, &m->a[k]);
    }
    settle(x);
}

/* What the call of a phase gives. An end waits while a phase runs again. */
int answers_result(answers_model_t *x)
{
    const bool again = x->again;
    const bool end = x->end;

    x->again = false;
    x->end = again && end;
    return (again ? 3 : end ? 2 : 0);
}
