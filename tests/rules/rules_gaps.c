/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "played.h"
#include "rules_answers.h"
#include "rules_kept.h"

/*
** The faults of a module at a barrier. Each kind has records of its own, with
** the number of the changes, and a gap that holds them back. The model says
** each record: docs/extern/bridge.h.md, *Failures*, and the texts that are in
** *A phase* and in docs/extern/bridge_abi.h.md, *A barrier*.
*/
constexpr uint32_t GAPS_KINDS = 4;
constexpr uint32_t GAPS_FRAMES = 14;
constexpr uint32_t GAPS_CALLS = 3;
constexpr uint32_t GAPS_SAID = 16;
constexpr uint32_t GAPS_WARNS = 3;
constexpr uint32_t GAPS_LEFT = 4;

static const char ME[] = "pa:one@0.1.0";

/* The text before the number of the changes, and the text after it. */
static const char *const TEXTS[GAPS_KINDS][2] = {
    { "module 'pa:one@0.1.0': [budget] messages of 16 bytes is used up. Not "
        "applied, of the changes it asked: ", "" },
    { "module 'pa:one@0.1.0' asked to destroy entities that carry nothing it "
        "may write. Left as they were: ", "" },
    { "module 'pa:one@0.1.0' asked to attach or detach a component of an id "
        "that spawn never handed it. Left undone: ", "" },
    { "module 'pa:one@0.1.0' changes nothing with ", " of its edits: their "
        "entity is dead, or a husk that they cannot change" }
};
static const char *const REASONS[GAPS_WARNS] = {
    "by entities it changed that could not be placed",
    "by destroys of entities that carry nothing it may write",
    "by attaches or detaches of an id that spawn never handed it"
};

typedef struct {
    bool said;
    uint64_t at;
    uint64_t sum;
    uint32_t held;
} gaps_gap_t;

typedef struct {
    plan_world_t w;
    int64_t gap;
    int64_t most;
    uint32_t asks[GAPS_FRAMES][GAPS_KINDS];
    bool idle[GAPS_FRAMES];
    bool even;
    gaps_gap_t gaps[GAPS_KINDS];
    char said[GAPS_SAID][PLAN_LINE];
    uint32_t said_count;
    int64_t failures;
    bool stopped;
    uint32_t more;
    uint32_t last;
    uint64_t id;
    uint32_t left;
} gaps_t;

static void set_gaps(host_t *h, void *ud)
{
    (void)ud;
    h->cfg.budget.messages = 16;
}

/*
** The calls of a frame: detaches of an id that is old, then attaches and
** destroys of ids that come later, then messages of 16 bytes, of which 1 fits.
*/
static void plan_frame(plan_t *p, const gaps_t *s, uint32_t f)
{
    static const uint32_t CALL[GAPS_KINDS] = { PLAYED_SEND, PLAYED_DESTROY,
        PLAYED_ATTACH, PLAYED_DETACH };
    static const uint32_t WHO[GAPS_KINDS] = { 0, PLAYED_NEXT, PLAYED_NEXT,
        PLAYED_OLD };
    char line[PLAN_LINE];
    int at = snprintf(line, sizeof(line), "c 0 %u %u,0,0,0", f + 1, f
        ? PLAYED_CALLS : PLAYED_SPAWN);

    for (uint32_t k = GAPS_KINDS; k-- > 0;)
        for (uint32_t i = 0; i < s->asks[f][k] + !k; i++)
            at += snprintf(line + at, sizeof(line) - (size_t)at,
                ",%u,%u,%u,0", CALL[k], WHO[k] + (k == 1 || k == 2 ? i : 0),
                k ? 1 : 0);
    plan_add(p, "%s", line);
}

/*
** In 1 seed of 2, each second frame changes nothing and each other one fails.
** So the module stops at the frame that the limit gives, and no other. The
** last fault of each of those frames is of the kind that the seed gives, and it
** is the reason of the stop: 6 seeds in a row have each of the 3 kinds.
*/
static bool open_gaps(gaps_t *s, uint64_t seed, rules_rng_t *r)
{
    const uint32_t last = (uint32_t)((seed - 1) % (2 * GAPS_WARNS));
    plan_module_t m = { .identity = ME, .file = "planned" };
    plan_t p = {};

    *s = (gaps_t){ .gap = rules_below(r, 4) ? 1 + (int64_t)rules_below(r, 50)
        : BRIDGE_NONE };
    s->even = last < GAPS_WARNS;
    s->most = s->even || rules_below(r, 2) ? 2 + (int64_t)rules_below(r, 4)
        : BRIDGE_NO_LIMIT;
    s->w = (plan_world_t){ .clock = answers_clock, .gap = s->gap,
        .set = set_gaps };
    m.failures = s->most;
    plan_add(&p, "t 1 %u 4 4 pa:Sent { uint32_t v; }", BRIDGE_MESSAGE);
    plan_add(&p, "t 1 %u 4 4 pa:Row { uint32_t v; }", BRIDGE_TABLE);
    plan_add(&p, "t 1 %u 4 4 pa:Echo { uint32_t v; }", BRIDGE_TABLE);
    plan_add(&p, "t 513 %u %u %u pa:List %s", BRIDGE_TABLE, PLAYED[4].size,
        PLAYED[4].align, PLAYED[4].desc);
    plan_add(&p, "o %u 1.1.1 - 2,3 2", (uint32_t)BRIDGE_ON_ENTER);
    plan_add(&p, "a 1 0,1");
    for (uint32_t k = 1; k <= GAPS_LEFT; k++)
        plan_add(&p, "c 2 %u %u,%u,3,1", k, PLAYED_RESIZE, PLAYED_PAST);
    for (uint32_t f = 0; f < GAPS_FRAMES; f++) {
        s->idle[f] = s->even ? f % 2 : f && !rules_below(r, 3);
        for (uint32_t k = 0; k < GAPS_KINDS; k++) {
            const bool must = s->even && k == last;
            const bool past = s->even && k > last && k < GAPS_WARNS;

            s->asks[f][k] = s->idle[f] || past || (rules_below(r, 3) && !must)
                ? 0 : 1 + rules_below(r, GAPS_CALLS);
        }
        if (!s->idle[f])
            plan_frame(&p, s, f);
    }
    return (!plan_open(&s->w) && !plan_load(&s->w, &p, &m)
        && !bridge_spawn(s->w.h.w, ME, &s->id, 1));
}

/*
** The host writes 2 times before a frame. After the first write, the observer
** leaves its changes in the queue, before the list of the second write. One is
** of an id that no entity has, and the write does not count it as its own. The
** next frame still counts each of its own edits. A barrier with a change of the
** module and no fault takes 1 failure away.
*/
static bool write_twice(gaps_t *s, rules_try_t *t)
{
    const uint32_t row = plan_find_type(s->w.h.w, "pa:Row");
    const uint32_t value = 7;
    const bridge_edit_t e[2] = {
        { BRIDGE_EDIT_ATTACH, row, s->id, &value },
        { BRIDGE_EDIT_DETACH, row, s->id, nullptr }
    };

    for (uint32_t i = 0; i < 2; i++) {
        if (bridge_write(s->w.h.w, ME, &e[i], 1))
            return (kept_fail(t, "no write: %s", plan_heard.error));
        s->failures -= s->failures > 0;
    }
    s->left++;
    return (true);
}

static void say(gaps_t *s, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vsnprintf(s->said[s->said_count++ % GAPS_SAID], PLAN_LINE, format, args);
    va_end(args);
}

/* A fault of n changes: a record, or 1 more that the gap holds back. */
static void fault(gaps_t *s, uint32_t k, uint32_t n)
{
    gaps_gap_t *g = &s->gaps[k];
    const uint64_t now = answers_now();

    if (s->gap != BRIDGE_NONE && g->said
        && now - g->at < (uint64_t)s->gap * 1'000'000u) {
        g->held++;
        g->sum += n;
        return;
    }
    if (g->held)
        say(s, "%s%u%s, and %llu more in %u records held back", TEXTS[k][0],
            n, TEXTS[k][1], (unsigned long long)g->sum, g->held);
    else
        say(s, "%s%u%s", TEXTS[k][0], n, TEXTS[k][1]);
    s->more += g->held;
    *g = (gaps_gap_t){ .said = true, .at = now };
}

/* The last record of each kind tells what its gap still holds. */
static void flush(gaps_t *s)
{
    const gaps_gap_t *g;

    for (uint32_t k = 0; k < GAPS_KINDS; k++) {
        g = &s->gaps[k];
        if (g->held && k < GAPS_WARNS)
            say(s, "%s%llu in %u records held back since the last of these "
                "lines", TEXTS[k][0], (unsigned long long)g->sum, g->held);
        else if (g->held)
            say(s, "module '%s' changes nothing with its edits: their entity "
                "is dead, or a husk that they cannot change: %llu in %u "
                "records held back since the last of these lines", ME,
                (unsigned long long)g->sum, g->held);
        s->last += g->held != 0;
        s->gaps[k].held = 0;
    }
}

/*
** A barrier counts 1 failure, and tells the last of its faults if it stops. A
** frame in which the module changes nothing leaves the count as it was.
*/
static void account(gaps_t *s, uint32_t f)
{
    const char *reason = nullptr;

    for (uint32_t k = 0; k < GAPS_KINDS; k++) {
        if (!s->asks[f][k])
            continue;
        fault(s, k, s->asks[f][k]);
        reason = k < GAPS_WARNS ? REASONS[k] : reason;
    }
    if (!reason) {
        s->failures -= s->failures > 0 && !s->idle[f];
        return;
    }
    s->failures++;
    if (s->most == BRIDGE_NO_LIMIT || s->failures < s->most)
        return;
    flush(s);
    say(s, "module '%s' is stopped: it reached its max_system_failures of "
        "%lld, %s", ME, (long long)s->most, reason);
    s->stopped = true;
}

/* The records of the level BRIDGE_WARN and above are those of the model. */
static bool judge(const gaps_t *s, uint32_t f, rules_try_t *t)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++) {
        if (plan_heard.r[i].level > BRIDGE_WARN)
            continue;
        if (n >= s->said_count || strcmp(plan_heard.r[i].text, s->said[n]))
            return (kept_fail(t, "frame %u: a record says '%s', and the "
                "model '%s'", f, plan_heard.r[i].text, n < s->said_count
                ? s->said[n] : ""));
        n++;
    }
    return (n == s->said_count || kept_fail(t, "frame %u: no record '%s'", f,
        s->said[n]));
}

/*
** With no clock, Bridge reads that of the platform. A gap of an hour holds the
** line of a system that fails again. A gap of 1 ms lets it out at some run, and
** the time of the system comes to more than 0. The load of the machine changes no
** answer: each wait has 2^24 runs, and a slow run can let out each of 3 lines. So
** 2 runs of 1 seed have other records here, and the same inputs.
*/
static bool try_platform(bool lengthy, rules_try_t *t)
{
    plan_world_t w = { .gap = lengthy ? 3'600'000 : 1, .profile = true };
    const plan_module_t m = { .identity = ME, .file = "planned",
        .failures = BRIDGE_NO_LIMIT };
    bridge_profile_row_t row = {};
    plan_t p = {};
    uint32_t said = 0;
    bool ok;

    plan_add(&p, "s update - - -");
    plan_add(&p, "r 0 0 1");
    ok = !plan_open(&w) && !plan_load(&w, &p, &m);
    for (uint32_t i = 0; ok && i < 1u << 24 && (i < 3 || !row.nanos
        || (!lengthy && said < 2)); i++) {
        plan_forget();
        ok = !bridge_run_phase(w.h.w, "update")
            && bridge_profile(w.h.w, &row, 1) == 1;
        said += plan_said("system 'sa' failed: it answered 3");
    }
    plan_close(&w);
    return ((ok && row.nanos && (lengthy ? said == 1 : said >= 2))
        || kept_fail(t, "with the clock of the platform, %u lines come, and "
        "the system takes %llu ns: %s", said, (unsigned long long)row.nanos,
        plan_heard.error));
}

bool rules_gaps(rules_try_t *t)
{
    static gaps_t s;
    static uint32_t more;
    static uint32_t last;
    static uint32_t stops;
    static uint32_t left;
    rules_rng_t r = { t->seed ^ 0xbb67ae8584caa73bull };
    uint64_t mark;
    bool ok;

    answers_start();
    ok = open_gaps(&s, t->seed, &r) || kept_fail(t, "no world: %s",
        plan_heard.error);

    /* A world counts the records that a gap held, also those of a run more. */
    inputs_run_once(true);
    for (uint32_t f = 0; ok && !s.stopped && f < GAPS_FRAMES; f++) {
        const uint64_t gap = s.gap == BRIDGE_NONE ? 1 : (uint64_t)s.gap
            * 1'000'000u;
        const uint64_t by[4] = { 0, gap, gap - 1, 1 };

        answers_advance(by[rules_below(&r, 4)]);
        plan_forget();
        s.said_count = 0;
        ok = (s.even || rules_below(&r, 4) || write_twice(&s, t))
            && (!bridge_run_phase(s.w.h.w, "update") || kept_fail(t,
            "no phase: %s", plan_heard.error));
        account(&s, f);
        ok = ok && judge(&s, f, t);
    }
    mark = inputs_mark();
    ok = ok && try_platform(rules_below(&r, 2), t);
    inputs_return(mark);
    plan_forget();
    s.said_count = 0;
    flush(&s);
    ok = ok && ((rules_below(&r, 2) ? !bridge_unload(s.w.h.w, ME) : true)
        || kept_fail(t, "no unload: %s", plan_heard.error));
    plan_close(&s.w);
    ok = ok && judge(&s, GAPS_FRAMES, t);
    rules_need("a record with more that its gap held", more += s.more);
    rules_need("the last record of a gap", last += s.last);
    rules_need("a stop by a fault of a barrier", stops += s.stopped);
    rules_need("a change that an observer left before a write", left += s.left);
    return (ok);
}
