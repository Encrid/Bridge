/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_kept.h"

/*
** Three modules have an observer of the same type. The first one writes the
** type before the others read it, so it runs beside none of them. A begin waits
** some time for the other kind, so that 2 calls that can meet do so. The slices
** of a split system do meet.
*/
constexpr uint32_t WATCH_MODULES = 3;
constexpr uint32_t WATCH_TURNS = 4;
constexpr uint32_t WATCH_WAIT = 400'000;
constexpr uint32_t WATCH_LONG = 400'000'000;

static const char *const ID[WATCH_MODULES] = { "pa:one@0.1.0",
    "pb:two@0.1.0", "pc:three@0.1.0" };
static const char *const READS[1] = { "pa:T" };

/* The open calls that read and that write, the calls, and the wrong steps. */
static _Atomic uint32_t open[2];
static _Atomic uint32_t calls;
static _Atomic uint32_t met;
static _Atomic uint32_t named;
static uint32_t most;

static void hear_step([[maybe_unused]] void *ud, const bridge_trace_t *t)
{
    const bool writes = !t->barrier && t->name[1] == 'a';
    uint32_t i = 0;

    named += t->observer != (t->barrier == 0);
    if (t->barrier)
        return;
    if (t->step != BRIDGE_TRACE_BEGIN) {
        open[writes]--;
        return;
    }
    calls++;
    open[writes]++;
    while (i < WATCH_WAIT && !open[!writes])
        i++;
    met += i < WATCH_WAIT;
}

static void set_threads(host_t *h, void *ud)
{
    h->cfg.threads = *(const uint32_t *)ud;
}

static bool open_world(plan_world_t *w, rules_try_t *t)
{
    static const char *const FILES[WATCH_MODULES] = { "planned",
        "planned-two", "planned-three" };
    bool ok = !plan_open(w);

    for (uint32_t i = 0; ok && i < WATCH_MODULES; i++) {
        const plan_module_t m = { .identity = ID[i], .file = FILES[i],
            .reads = READS, .read_count = i != 0 };
        plan_t p = {};

        plan_add(&p, i ? "f pa:T 4" : "t 1 1 4 4 pa:T { uint32_t v; }");
        plan_add(&p, "o %u 0.%u.%u - - -", (uint32_t)BRIDGE_ON_ENTER,
            (uint32_t)(i ? BRIDGE_READ : BRIDGE_WRITE), (uint32_t)BRIDGE_AND);
        ok = !plan_load(w, &p, &m);
    }
    ok = ok && !bridge_set_trace(w->h.w, hear_step, nullptr);
    return (ok || kept_fail(t, "no world: %s", plan_heard.error));
}

/* Two slices of a split system begin before 1 of them ends. */
static void hear_slice([[maybe_unused]] void *ud, const bridge_trace_t *t)
{
    if (t->barrier || t->step != BRIDGE_TRACE_BEGIN)
        return;
    calls++;
    for (volatile uint32_t i = 0; calls < 2 && i < most; i++)
        continue;
    met += calls >= 2;
}

/*
** The places and the values of the header that a module of v0.16.0 reads in
** its init: BRIDGE_ABI, the scratch arena, no system, no observer and the
** level of the log. These numbers never change: such a module still loads.
*/
static bool judge_words(rules_try_t *t)
{
    static const uint32_t WORDS[5][2] = { { 0, 1 }, { 4, 152 },
        { 64, 4294967295 }, { 68, 0 }, { 72, 6 } };
    uint32_t n = 0;

    for (uint32_t i = 0; i < plan_heard.count; i++) {
        const plan_record_t *k = &plan_heard.r[i];

        if (strcmp(k->text, "word"))
            continue;
        if (n == 5 || memcmp(k->arg, WORDS[n], sizeof(WORDS[n])))
            return (kept_fail(t, "the header has %u at %u", k->arg[1],
                k->arg[0]));
        n++;
    }
    return (n == 5 || kept_fail(t, "the init reads %u words", n));
}

/* Init reads its settings at the start of the arena, and a system has none. */
static bool judge_given(rules_try_t *t)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < plan_heard.count; i++) {
        const plan_record_t *k = &plan_heard.r[i];

        if (strcmp(k->text, "given"))
            continue;
        if (n++ ? k->arg[0] || k->arg[1] : k->arg[0] != 152 || !k->arg[1])
            return (kept_fail(t, "call %u has %u settings at %u", n,
                k->arg[1], k->arg[0]));
    }
    return (n > 1 || kept_fail(t, "%u calls tell their settings", n));
}

/*
** The header of a module of 1 slice ends at 148 bytes, with zeros past it.
** That of a module of more has its slice and the count of them there: init
** is slice 0 of 1, and each slice of a system has a number.
*/
static bool judge_heads(uint32_t split, rules_try_t *t)
{
    const uint32_t size = split > 1 ? 152 : 148;
    const uint32_t slices = split > 1 ? split : 1;
    uint32_t seen = 0;
    uint32_t heads = 0;

    for (uint32_t i = 0; i < plan_heard.count; i++) {
        const plan_record_t *k = &plan_heard.r[i];
        const uint32_t of = split < 2 ? 0 : heads ? split : 1;

        if (strcmp(k->text, "head"))
            continue;
        if (k->arg[0] != size || k->arg[1] >> 16 != of)
            return (kept_fail(t, "a header of %u slices has %u bytes, and "
                "%#x follows", split, k->arg[0], k->arg[1]));
        seen |= heads++ ? 1u << k->arg[1] % 65536 % 32 : 0;
    }
    return ((heads == 1 + slices && seen == (1u << slices) - 1)
        || kept_fail(t, "%u calls of %u slices have the numbers %#x", heads,
        split, seen));
}

static bool overlap_slices(uint32_t threads, uint32_t split, rules_try_t *t)
{
    const plan_module_t m = { .identity = ID[0], .file = "planned",
        .split = (uint8_t)split, .guarded = true };
    plan_world_t w = { .set = set_threads, .ud = &threads };
    plan_t p = {};
    bool ok;

    plan_add(&p, "t 1 1 4 4 pa:T { uint32_t v; }");
    plan_add(&p, "l 4");
    plan_add(&p, "k update %u 0.1.1 - -", (uint32_t)BRIDGE_RUN_SPLIT);
    plan_forget();
    ok = (!plan_open(&w) && !plan_load(&w, &p, &m)
        && !bridge_set_trace(w.h.w, hear_slice, nullptr)) || kept_fail(t,
        "no world: %s", plan_heard.error);
    calls = 0;
    met = 0;
    most = split > 1 ? WATCH_LONG : 0;
    ok = ok && !bridge_run_phase(w.h.w, "update");
    plan_close(&w);
    if (!ok || !judge_words(t) || !judge_given(t) || !judge_heads(split, t))
        return (false);
    return (split < 2 || met >= 2 || kept_fail(t, "%u slices of %u run "
        "beside each other on %u threads", met, split, threads));
}

bool rules_turns_watch(uint32_t threads, uint32_t split, rules_try_t *t)
{
    static const uint32_t zero;
    static const bridge_order_t order[2] = { { "pa:one:oa", "pb:two:oa" },
        { "pa:one:oa", "pc:three:oa" } };
    plan_world_t w = { .set = set_threads, .ud = &threads, .order = order,
        .order_count = 2 };
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &zero };
    bool ok = open_world(&w, t);

    calls = 0;
    met = 0;
    named = 0;
    if (ok)
        e.type = plan_find_type(w.h.w, READS[0]);
    for (uint32_t i = 0; ok && i < WATCH_TURNS; i++)
        ok = (!bridge_spawn(w.h.w, ID[0], &e.id, 1)
            && !bridge_write(w.h.w, ID[0], &e, 1)) || kept_fail(t,
            "no entity: %s", plan_heard.error);
    plan_close(&w);
    if (ok && (calls != WATCH_TURNS * WATCH_MODULES || met || named))
        return (kept_fail(t, "of %u calls of observers, %u run beside one "
            "that they must not, and %u steps have a wrong flag", calls, met,
            named));
    return (ok && overlap_slices(threads, split, t));
}
