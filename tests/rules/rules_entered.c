/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_entered.h"
#include "rules_texts.h"

/*
** A host calls a random function of the library while a call of the world
** runs: from the sink, or from a second thread that the trace starts. Such
** a call does nothing, writes no record and leaves the rooms of the host.
** docs/extern/bridge.h.md, *The library* and *bridge_sink_fn_t*, state its
** result. Between 2 phases each function answers, a function that reads
** gives 1 answer 2 times, and a wrong place gives -1. At the end the world
** equals its twin, which got none of these calls.
*/
constexpr uint32_t ENTERED_FRAMES = 12;

typedef struct {
    alignas(8) uint8_t room[2][ENTERED_ROOM];
    int64_t got[2];
} entered_out_t;

typedef struct {
    plan_world_t w;
    const entered_fn_t *f;
    entered_out_t out;
    bool armed;
    uint32_t records;
    uint32_t inside;
} entered_t;

static entered_t *now;
static const entered_fn_t *functions;
static uint32_t functions_count;

static void call(entered_t *s, uint32_t k, uint32_t at)
{
    memset(s->out.room[k], ENTERED_FILL, ENTERED_ROOM);
    s->out.got[k] = s->f->call(s->w.h.w, s->out.room[k], at);
}

/* Counts the records of the call that this record is inside of. */
static void hear(void *ud, const bridge_record_t *r)
{
    entered_t *s = now;

    plan_hear(ud, r);
    s->records++;
    if (!s->armed)
        return;
    s->armed = false;
    s->inside = s->records;
    call(s, 0, 0);
    s->inside = s->records - s->inside;
}

static void run_thread(void *arg)
{
    texts_call_here();
    call(arg, 0, 0);
}

static void hear_step(void *ud, [[maybe_unused]] const bridge_trace_t *t)
{
    entered_t *s = ud;
    host_thread_t thread = { .run = run_thread, .arg = s };

    if (!s->armed)
        return;
    s->armed = false;
    s->inside = s->records;
    host_thread_start(&thread);
    host_thread_join(&thread);
    s->inside = s->records - s->inside;
}

static bool is_filled(const uint8_t *room)
{
    uint32_t i = 0;

    while (i < ENTERED_ROOM && room[i] == ENTERED_FILL)
        i++;
    return (i == ENTERED_ROOM);
}

/* A function of the lists answers in the sink, and not in a 2nd thread. */
static bool judge_inside(const entered_t *s, bool thread, rules_try_t *t)
{
    const bool lists = s->f->kind == LISTS && !thread;
    const int64_t want = s->f->kind == GIVES_1 ? 1 : -1;

    if (s->armed)
        return (kept_fail(t, "no call from the %s", thread ? "thread"
            : "sink"));
    if (lists ? s->out.got[0] < 0 : s->out.got[0] != want
        || !is_filled(s->out.room[0]) || s->inside)
        return (kept_fail(t, "%s from the %s gives %lld, with %u records",
            s->f->name, thread ? "other thread" : "sink",
            (long long)s->out.got[0], s->inside));
    return (true);
}

/* Between 2 phases, a read answers 2 times the same, or a wrong place -1. */
static bool judge_free(entered_t *s, rules_rng_t *r, rules_try_t *t)
{
    const bool past = rules_below(r, 3) == 0;
    const uint32_t at = past ? 1000 + rules_below(r, 9) : 0;
    int64_t want = -1;
    const char *name;

    s->f = &functions[ENTERED_CHANGES + rules_below(r, functions_count
        - ENTERED_CHANGES)];
    name = s->f->name;
    call(s, 0, at);
    call(s, 1, at);
    if (s->out.got[0] != s->out.got[1] || memcmp(s->out.room[0],
        s->out.room[1], ENTERED_ROOM))
        return (kept_fail(t, "%s gives 2 answers, %lld and %lld", name,
            (long long)s->out.got[0], (long long)s->out.got[1]));
    if (at && entered_has_place(s->f, &want))
        return ((s->out.got[0] == want && is_filled(s->out.room[0]))
            || kept_fail(t, "%s of the place %u gives %lld", name, at,
            (long long)s->out.got[0]));
    return (s->out.got[0] >= 0 || kept_fail(t, "%s gives %lld", name,
        (long long)s->out.got[0]));
}

static bool open_world(entered_t *s, rules_try_t *t)
{
    const plan_module_t m = { .identity = ENTERED_ME, .file = "planned" };
    static const uint32_t value[4] = { 8, 2, 5, 6 };
    uint64_t id = 0;
    bridge_edit_t e[2] = { { BRIDGE_EDIT_ATTACH, 0, 0, value },
        { BRIDGE_EDIT_ATTACH, 3, 0, value } };
    plan_t p = {};
    bool ok;

    now = s;
    s->w = (plan_world_t){ .wide = true };
    plan_add(&p, "t 1 1 4 4 pa:T { uint32_t v; }");
    plan_add(&p, "t 1 2 4 4 pa:U { uint32_t v; }");
    plan_add(&p, "t 1 6 4 4 pa:V { uint32_t v; }");
    plan_add(&p, "t 1 1 16 4 pa:W { struct { bridge_items_t head; "
        "uint32_t items[2]; } a; }");
    plan_add(&p, "s update 0.1.1 - -");
    plan_add(&p, "s update 0.1.1 0 -");
    ok = !plan_open(&s->w);
    if (ok) {
        (void)bridge_destroy(s->w.h.w);
        s->w.h.w = bridge_create(&s->w.h.cfg, hear, nullptr);
        ok = s->w.h.w && !plan_load(&s->w, &p, &m)
            && !bridge_spawn(s->w.h.w, ENTERED_ME, &id, 1);
        e[0].id = id;
        e[1].id = id;
        ok = ok && !bridge_write(s->w.h.w, ENTERED_ME, e, 2)
            && !bridge_set_trace(s->w.h.w, hear_step, s);
    }
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

/* The other thread calls the world while no call of it runs: HOS-25. */
static bool run_apart(entered_t *s, rules_try_t *t)
{
    host_thread_t thread = { .run = run_thread, .arg = s };

    s->f = &functions[4];
    host_thread_start(&thread);
    host_thread_join(&thread);
    return (!s->out.got[0] || kept_fail(t, "a phase on another thread gives "
        "%lld", (long long)s->out.got[0]));
}

/* With the flag between, the judged call comes after the phase. */
bool rules_entered(rules_try_t *t)
{
    static entered_t s[2];
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull + 61 };
    uint32_t first;
    const bool between = t->flag && !strcmp(t->flag, "between");
    uint64_t sums[2] = {};
    bool ok;

    /* It calls from other threads, which may not take an image. */
    inputs_stay();
    inputs_meet(false);
    memset(s, 0, sizeof(s));
    functions_count = entered_list(&functions);
    first = (uint32_t)(t->seed % functions_count);
    ok = open_world(&s[1], t) && open_world(&s[0], t);
    for (uint32_t i = 0; ok && i < ENTERED_FRAMES; i++) {
        const bool thread = i & 1;

        s[0].f = &functions[(first + i / 2) % functions_count];
        now = &s[0];
        if (!thread)
            (void)bridge_set_trace(s[0].w.h.w, nullptr, nullptr);
        s[0].armed = true;
        ok = !bridge_run_phase(s[0].w.h.w, "update");
        if (ok && between)
            call(&s[0], 0, 0);
        if (ok && between && !strcmp(s[0].f->name, "bridge_destroy"))
            s[0].w.h.w = nullptr;
        ok = ok && judge_inside(&s[0], thread, t);
        if (!thread)
            (void)bridge_set_trace(s[0].w.h.w, hear_step, &s[0]);
        ok = ok && judge_free(&s[0], &r, t) && run_apart(&s[0], t);
        now = &s[1];
        for (uint32_t k = 0; ok && k < 2; k++)
            ok = !bridge_run_phase(s[1].w.h.w, "update");
    }
    for (uint32_t i = 0; i < 2; i++) {
        now = &s[i];
        if (s[i].w.h.w)
            (void)bridge_checksum(s[i].w.h.w, &sums[i]);
        plan_close(&s[i].w);
    }
    if (ok && sums[0] != sums[1])
        ok = kept_fail(t, "the world differs from its twin");
    printf("entered: seed %llu: %u frames\n", (unsigned long long)t->seed,
        ENTERED_FRAMES);
    return (ok && entered_try_held(t->seed, t) && entered_try_stops(t->seed, t)
        && entered_try_rooms(t));
}
