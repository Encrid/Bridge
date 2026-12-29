/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "bridge_cut_test.h"
#include "cut.h"
#include "rules_kept.h"

/*
** Each slice of a split system answers by itself. The system fails 1 time if a
** slice fails, with the reason of the first one. It asks for its phase again,
** or for the end of the run, if a slice does, also beside one that fails:
** docs/extern/bridge_abi.h.md, *A split system*. The profile has the sum of the
** calls and of the times. The clock moves 1 each time that Bridge reads it.
** A second system runs after or before it. Each slice of both walks the same
** tables, also those of a term of BRIDGE_CHANGED.
*/
static const char ME[] = "pa:one@0.1.0";

constexpr uint32_t SLICED_CALLS = 12;
constexpr uint32_t SLICED_FEW = 4;
constexpr uint32_t SLICED_WHATS = 5;
constexpr uint32_t SLICED_TRAP = 4;
constexpr uint32_t SLICED_TYPES = 5;
constexpr uint32_t SLICED_ROUNDS = 24;
constexpr uint32_t SLICED_WORLDS = 4;

/* What tests/modules/planned_answer.c does for a number, and what it says. */
static const struct {
    uint32_t number;
    const char *why;
} WHAT[SLICED_WHATS] = { { 0, nullptr }, { 1, "it answered 3" },
    { 2, nullptr }, { 3, nullptr }, { 5, "trapped: the module asked for it" } };

static uint64_t read_clock([[maybe_unused]] void *ud)
{
    static uint64_t now;

    return (++now);
}

/* On 1 thread the slices run in their order, and take turns in the list. */
static void set_world(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.threads = 1;
    h->cfg.track_changes = BRIDGE_TRUE;
}

/* An end that is asked for waits while the phase runs again. */
static bool judge(const uint32_t *what, uint32_t slices, int got,
    bool *waits, rules_try_t *t)
{
    const char *why = nullptr;
    bool end;
    char want[96];
    bool has[SLICED_WHATS] = {};

    for (uint32_t i = 0; i < slices; i++) {
        has[what[i]] = true;
        why = why ? why : WHAT[what[i]].why;
    }
    end = has[2] || *waits;
    *waits = has[3] && end;
    snprintf(want, sizeof(want), "system 'sa' failed: %s", why ? why : "");
    return ((got == (has[3] ? 3 : end ? 2 : 0)
        && plan_count_text("system 'sa' failed") == (why != nullptr)
        && plan_count_text(want) == (why != nullptr)
        && plan_count_text("asks for its phase again") == has[3]
        && plan_count_text("asks for the end of the run") == has[2])
        || kept_fail(t, "%u slices answer %u %u %u %u: the phase gives %d "
            "with %u records, and not \"%s\": %s", slices, what[0], what[1],
            what[2], what[3], got, plan_heard.count, why ? want : "",
            plan_heard.error));
}

/* Every slice of both says the rows of the type if they changed, or none. */
static bool judge_walks(uint32_t slices, uint32_t rows, rules_try_t *t)
{
    const plan_record_t *k = plan_heard.r;
    uint32_t count = 0;

    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        count += !strcmp(k[i].text, "ran") && k[i].arg[0] == rows
            && k[i].arg[1] == (rows != 0);
    return (count == 2 * slices || kept_fail(t, "%u of 2 x %u slices walk %u rows "
        "that changed", count, slices, rows));
}

/* The host gives the type to a new entity, so its column changes. */
static bool attach(plan_world_t *w)
{
    static const uint32_t zero;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &zero,
        .type = plan_find_type(w->h.w, "pa:Own") };

    return (!bridge_spawn(w->h.w, ME, &e.id, 1)
        && !bridge_write(w->h.w, ME, &e, 1));
}

static bool judge_times(plan_world_t *w, uint32_t calls, rules_try_t *t)
{
    bridge_profile_row_t rows[2] = {};
    const int got = bridge_profile(w->h.w, rows, 2);
    bool ok = got == 2;

    for (uint32_t i = 0; i < 2; i++)
        ok = ok && rows[i].calls == calls && rows[i].nanos == calls;
    return (ok || kept_fail(t, "the profile has %d rows, with %llu calls in "
        "%llu, and the slices had %u", got, (unsigned long long)rows[0].calls,
        (unsigned long long)rows[0].nanos, calls));
}

static bool load(plan_world_t *w, const uint32_t *what, uint32_t slices)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .failures = BRIDGE_NO_LIMIT, .split = (uint8_t)slices };
    char line[PLAN_LINE];
    int used = snprintf(line, sizeof(line), "r 0 0 ");
    plan_t p = {};

    for (uint32_t i = 0; i < SLICED_CALLS; i++)
        used += snprintf(line + used, sizeof(line) - (size_t)used, "%s%u",
            i ? "," : "", WHAT[what[i]].number);
    plan_add(&p, "t 1 %u 4 4 pa:Own { uint32_t v; }", BRIDGE_TABLE);
    plan_add(&p, "k update %u 0.1.%u - 0", BRIDGE_RUN_SPLIT,
        (uint32_t)BRIDGE_CHANGED);
    plan_add(&p, "k update %u 0.1.%u 0 -", BRIDGE_RUN_SPLIT,
        (uint32_t)BRIDGE_CHANGED);
    plan_add(&p, "%s", line);
    return (!plan_load(w, &p, &m));
}

/*
** A slice that asked for something traps in its next run at times. In the first
** run the first 2 slices fail, each with a reason of its own.
*/
static void draw(uint32_t *what, uint32_t slices, rules_rng_t *r)
{
    for (uint32_t i = 0; i < SLICED_CALLS; i++) {
        what[i] = rules_below(r, 2) ? rules_below(r, SLICED_WHATS) : 0;
        if (i >= slices && what[i - slices] > 1 && rules_below(r, 2))
            what[i] = SLICED_TRAP;
    }
    what[0] = 1;
    what[1] = SLICED_TRAP;
}

bool kept_answer_slices(uint32_t slices, rules_rng_t *r, rules_try_t *t)
{
    static plan_world_t w;
    uint32_t what[SLICED_CALLS + SLICED_FEW] = {};
    uint32_t rows = 0;
    bool waits = false;
    bool adds;
    bool ok;

    draw(what, slices, r);
    w = (plan_world_t){ .gap = BRIDGE_NONE, .profile = true,
        .clock = read_clock, .set = set_world };
    ok = (!plan_open(&w) && load(&w, what, slices)) || kept_fail(t,
        "no world of slices: %s", plan_heard.error);
    for (uint32_t i = 0; ok && i < SLICED_CALLS / slices; i++) {
        plan_forget();
        adds = rules_below(r, 2) != 0;
        rows += adds;
        ok = !adds || attach(&w) || kept_fail(t, "no entity: %s",
            plan_heard.error);
        ok = ok && judge(what + i * slices, slices, bridge_run_phase(w.h.w,
            "update"), &waits, t);
        ok = ok && judge_walks(slices, adds ? rows : 0, t)
            && judge_times(&w, (i + 1) * slices, t);
    }
    plan_close(&w);
    return (ok);
}

/*
** A new entity with the first type, and with the other ones whose bit is set. It
** gets them in 1 write or in 2, so the count of the barriers differs.
*/
static bool add_kind(plan_world_t *w, uint32_t kind, bool twice)
{
    static const uint32_t zero;
    bridge_edit_t e[SLICED_TYPES];
    uint32_t count = 0;
    uint64_t id;
    char name[8];
    bool ok = !bridge_spawn(w->h.w, ME, &id, 1);

    for (uint32_t i = 0; i < SLICED_TYPES; i++) {
        (void)snprintf(name, sizeof(name), "pa:T%u", i);
        if (!i || kind >> (i - 1) & 1)
            e[count++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH,
                plan_find_type(w->h.w, name), id, &zero };
    }
    if (twice && count > 1) {
        count--;
        ok = ok && !bridge_write(w->h.w, ME, e + count, 1);
    }
    return (ok && !bridge_write(w->h.w, ME, e, count));
}

/* The step with which a count of 0 gets to 2^32 - 1 in this odd number. */
static uint32_t get_step(uint32_t publishes)
{
    uint32_t inverse = publishes;

    for (uint32_t i = 0; i < 5; i++)
        inverse *= 2 - publishes * inverse;
    return (0 - inverse);
}

/* So many slices, of all of them, must walk these rows and tables. */
static bool count_round(plan_world_t *w, const uint32_t slices[2],
    uint32_t rows, uint32_t tables, rules_try_t *t)
{
    const plan_record_t *k = plan_heard.r;
    uint32_t count = 0;

    plan_forget();
    if (bridge_run_phase(w->h.w, "update"))
        return (kept_fail(t, "no phase: %s", plan_heard.error));
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        count += !strcmp(k[i].text, "ran") && k[i].arg[0] == rows
            && k[i].arg[1] == tables;
    return (count == slices[0] || kept_fail(t, "%u of %u slices walk the %u "
        "rows of %u tables, and not %u", count, slices[1], rows, tables,
        slices[0]));
}

static bool open_counted(plan_world_t *w, uint32_t slices, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .split = (uint8_t)slices };
    plan_t p = {};

    *w = (plan_world_t){ .wide = true };
    for (uint32_t i = 0; i < SLICED_TYPES; i++)
        plan_add(&p, "t 1 %u 4 4 pa:T%u { uint32_t v; }", BRIDGE_TABLE, i);
    plan_add(&p, "k update %u 0.%u.%u - -", BRIDGE_RUN_SPLIT,
        (uint32_t)BRIDGE_READ, (uint32_t)BRIDGE_AND);
    return ((!plan_open(w) && !plan_load(w, &p, &m)) || kept_fail(t,
        "no world of slices: %s", plan_heard.error));
}

/*
** With a step of 0, a publish moves no count. Then all slices see the first table,
** as each new slice takes what its module has, and only the first slice sees the
** second one. So the step has an effect, and the claim on its end is not empty:
** docs/tests/rules.md, *The work*.
*/
static bool try_step(uint32_t slices, rules_try_t *t)
{
    static plan_world_t w;
    bool ok = open_counted(&w, slices, t);

    (void)cut_publishes(0);
    for (uint32_t i = 0; ok && i < 2; i++)
        ok = (add_kind(&w, i, false) || kept_fail(t, "no entity: %s",
            plan_heard.error)) && count_round(&w, (uint32_t[2]){ i ? 1
            : slices, slices }, 1 + i, 1 + i, t);
    (void)cut_publishes(1);
    plan_close(&w);
    return (ok);
}

static bool count_world(uint32_t slices, uint32_t publishes, rules_rng_t *r,
    rules_try_t *t)
{
    static plan_world_t w;
    const uint32_t turn = 1 + 2 * rules_below(r, 8);
    uint32_t seen = 0;
    uint32_t tables = 0;
    uint32_t kind;
    bool ok;

    (void)cut_publishes(get_step(publishes));
    ok = open_counted(&w, slices, t);
    for (uint32_t i = 1; ok && i <= SLICED_ROUNDS; i++) {
        kind = i * turn % (1u << (SLICED_TYPES - 1));
        tables += !(seen >> kind & 1);
        seen |= 1u << kind;
        ok = (add_kind(&w, kind, rules_below(r, 2)) || kept_fail(t,
            "no entity: %s", plan_heard.error))
            && count_round(&w, (uint32_t[2]){ slices, slices }, i, tables, t);
    }
    (void)cut_publishes(1);
    plan_close(&w);
    return (ok);
}

/*
** Each slice walks the tables that the last barrier gave to its module, however
** often Bridge told it of new ones. The count of that has 32 bits and passes
** its end here: only the test build moves it so far, each time by the same step.
*/
bool kept_count_slices(uint32_t slices, rules_rng_t *r, rules_try_t *t)
{
    bool ok = !cut_can() || try_step(slices, t);

    for (uint32_t i = 0; ok && i < SLICED_WORLDS; i++)
        ok = count_world(slices, 7 + 2 * (3 * i + rules_below(r, 3)), r, t);
    return (ok);
}
