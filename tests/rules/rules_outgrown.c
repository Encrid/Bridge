/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_kept.h"

/*
** The spans of a module hold 4 bytes for each table that each system walks,
** rounded up to 8, then 8 bytes for each id that a target term lists and 16 for
** each trigger of the barrier, then the values of the messages that it hears,
** beside what the load asks. The messages are at most 1 for each 16 bytes of
** the spans. Each barrier can make tables, and the module runs until they do
** not fit:
** docs/extern/bridge.h.md, *The private memory*.
*/
constexpr uint32_t OUTGROWN_TYPES = 4;
constexpr uint32_t OUTGROWN_SYSTEMS = 2;
constexpr uint32_t OUTGROWN_AIMED = 2;
constexpr uint32_t OUTGROWN_FRAMES = 14;
constexpr uint32_t OUTGROWN_IDS = 6;
constexpr uint32_t OUTGROWN_SENT = 400;

static const char ME[] = "pa:one@0.1.0";
static const char *const NAMES[OUTGROWN_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3" };

/* The bit k of made tells of a table with the set of types k. */
typedef struct {
    plan_world_t w;
    uint32_t mask[OUTGROWN_SYSTEMS];
    uint32_t made;
    uint32_t told;
    uint32_t named;
    uint32_t sent;
    uint32_t spans;
    bool fails;
    bool many;
} outgrown_t;

static void keep_tables(host_t *h, [[maybe_unused]] void *ud)
{
    h->cfg.table_keep = 100'000;
    h->cfg.budget.messages = 1 << 14;
    h->cfg.budget.references = OUTGROWN_FRAMES * OUTGROWN_IDS;
}

/*
** The private memory begins with the header, and ends with the spans at the end
** of a granule. So a write after them is no write into the module.
*/
static void set_spans(bridge_module_config_t *cfg, void *ud)
{
    const outgrown_t *s = ud;

    cfg->spans = s->spans;
    cfg->scratch = 2 * (uint32_t)HOST_TESTS_GRANULE
        - BRIDGE_HEADER_SPLIT - cfg->log_ring - ((s->spans + 7) & ~7u);
}

/*
** The 2 last systems list the entities whose target has T0. They are of a phase
** that never runs, since they have ids where the others have tables. If the list
** of none of them fits, the record names the first one.
*/
static int load(outgrown_t *s, uint32_t spans)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .guarded = true, .fails = s->fails, .state = set_spans, .ud = s };
    plan_t p = {};
    char text[40];

    s->spans = spans;
    for (uint32_t k = 0; k < OUTGROWN_TYPES; k++)
        plan_add(&p, "t 1 1 4 4 %s { uint32_t v; }", NAMES[k]);
    for (uint32_t i = 0; i < OUTGROWN_SYSTEMS; i++) {
        int at = 0;

        for (uint32_t k = 0; k < OUTGROWN_TYPES; k++)
            if (s->mask[i] >> k & 1)
                at += snprintf(text + at, sizeof(text) - (size_t)at,
                    "%s%u.1.%u", at ? "," : "", k, BRIDGE_AND);
        plan_add(&p, "s update %s - -", text);
    }
    plan_add(&p, "t 1 1 8 8 pa:To { bridge_ref_clear_t to; }");
    for (uint32_t i = 0; i < OUTGROWN_AIMED; i++)
        plan_add(&p, "s present %u.1.%u,0.1.%u - -", OUTGROWN_TYPES,
            BRIDGE_AND, (uint32_t)BRIDGE_TARGET_AND);
    plan_add(&p, "o %u 0.1.1 - - -", (uint32_t)BRIDGE_ON_ATTACH);
    plan_add(&p, "t 1 %u 4 4 pa:Sent { uint32_t v; }", (uint32_t)BRIDGE_MESSAGE);
    plan_add(&p, "o %u %u.1.1 - - %u", (uint32_t)BRIDGE_ON_MESSAGE,
        OUTGROWN_TYPES + 1, OUTGROWN_TYPES + 1);
    return (plan_load(&s->w, &p, &m));
}

/*
** The bytes that the load asks. A refusal has those of the calls until then, so
** each load with them comes to a later call.
*/
static uint32_t find_least(outgrown_t *s)
{
    static const char KEY[] = "which with its queries is ";
    const bool fails = s->fails;
    const char *at = KEY;
    uint32_t least = 0;
    uint32_t need = 16;

    s->fails = false;
    while (at && need > least && load(s, need)) {
        least = need;
        at = strstr(plan_heard.error, KEY);
        need = at ? (uint32_t)strtoul(at + strlen(KEY), nullptr, 10) : 0;
        plan_forget();
    }
    s->fails = fails;
    return (at && need > least && !bridge_unload(s->w.h.w, ME) ? need : 0);
}

/* Each new entity names itself, and gets a set of types: a table that stays. */
static bool make_table(outgrown_t *s, uint32_t set, uint32_t count)
{
    static const uint32_t zero;
    bridge_edit_t e[OUTGROWN_IDS * (OUTGROWN_TYPES + 1) + OUTGROWN_SENT];
    uint64_t ids[OUTGROWN_IDS];
    uint32_t n = 0;

    if (bridge_spawn(s->w.h.w, ME, ids, count))
        return (false);
    for (uint32_t i = 0; i < count * OUTGROWN_TYPES; i++)
        if (set >> i % OUTGROWN_TYPES & 1)
            e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
                s->w.h.w, NAMES[i % OUTGROWN_TYPES]), ids[i / OUTGROWN_TYPES],
                &zero };
    for (uint32_t i = 0; i < count; i++)
        e[n++] = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(
            s->w.h.w, "pa:To"), ids[i], &ids[i] };
    for (uint32_t i = 0; i < s->sent; i++)
        e[n++] = (bridge_edit_t){ BRIDGE_EDIT_SEND, plan_find_type(
            s->w.h.w, "pa:Sent"), 0, &zero };
    s->made |= 1u << set;
    s->named += set & 1 ? count : 0;
    s->told = set & 1 ? count : 0;
    return (!bridge_write(s->w.h.w, ME, e, n));
}

static uint32_t count_walked(const outgrown_t *s, uint32_t i)
{
    uint32_t n = 0;

    for (uint32_t set = 1; set < 1u << OUTGROWN_TYPES; set++)
        n += (s->made >> set & 1) && (set & s->mask[i]) == s->mask[i];
    return (n);
}

static uint32_t count_bytes(const outgrown_t *s)
{
    uint32_t bytes = 4 * OUTGROWN_AIMED
        * (uint32_t)__builtin_popcount(s->made);

    for (uint32_t i = 0; i < OUTGROWN_SYSTEMS; i++)
        bytes += 4 * count_walked(s, i);
    return ((bytes + 7) / 8 * 8);
}

/* Each system runs and walks each table that has its types. */
static bool judge_runs(const outgrown_t *s, rules_try_t *t)
{
    char name[] = "sa";
    uint32_t ran = 0;

    for (uint32_t k = 0; k < plan_heard.count && k < PLAN_HEARD; k++) {
        const plan_record_t *r = &plan_heard.r[k];

        if (strcmp(r->text, "ran"))
            continue;
        for (uint32_t i = 0; i < OUTGROWN_SYSTEMS; i++) {
            name[1] = (char)('a' + i);
            if (strstr(r->system, name) && r->arg[1] != count_walked(s, i))
                return (kept_fail(t, "system %u walks %u tables, and the "
                    "model %u", i, r->arg[1], count_walked(s, i)));
        }
        ran++;
    }
    return (ran == OUTGROWN_SYSTEMS || kept_fail(t, "%u systems run, with "
        "\"%s\"", ran, plan_heard.error));
}

/* The bytes with the lists of the first i systems that have ids. */
static uint32_t count_listed(const outgrown_t *s, uint32_t i)
{
    return (count_bytes(s) + i * 8 * s->named);
}

static bool is_full(const outgrown_t *s, uint32_t room)
{
    return (count_listed(s, 2) + 16 * s->told + 4 * s->sent > room
        || s->sent > s->spans / 16);
}

/* The barrier stops the module, and on_error can stop the world with it. */
static bool judge_stop(const outgrown_t *s, uint32_t room, rules_try_t *t)
{
    char want[PLAN_LINE];
    const int got = bridge_run_phase(s->w.h.w, "update");

    snprintf(want, sizeof(want), "module '%s' is stopped: %s no longer fits "
        "in its spans of %u bytes", ME, count_bytes(s) > room
        ? "what its queries match" : count_listed(s, 1) > room
        ? "the list of its system or observer 'sc'"
        : count_listed(s, 2) > room
        ? "the list of its system or observer 'sd'"
        : count_listed(s, 2) + 16 * s->told > room
        ? "the list of its system or observer 'oa'"
        : "the list of its system or observer 'ob'", s->spans);
    if (!plan_said(want))
        return (kept_fail(t, "no record \"%s\", and the last one is \"%s\"",
            want, plan_heard.error));
    if (plan_count_said("ran", ME))
        return (kept_fail(t, "a stopped module runs"));
    return (!got == !s->fails || kept_fail(t, "the next phase gives %d, with "
        "on_error %s", got, s->fails ? "fail" : "skip"));
}

/* No table goes, so the most that lived at once are those that live now. */
static bool judge_tables(const outgrown_t *s, rules_try_t *t)
{
    const uint32_t made = (uint32_t)__builtin_popcount(s->made);
    bridge_budget_t used = {};
    bridge_budget_t most = {};

    (void)bridge_usage(s->w.h.w, &used, &most);
    return ((used.tables == made && most.tables == made) || kept_fail(t,
        "%u tables are used and %u at most, and the writes made %u",
        used.tables, most.tables, made));
}

static bool grow(outgrown_t *s, rules_rng_t *r, uint32_t room,
    uint32_t seen[8], rules_try_t *t)
{
    for (uint32_t f = 0; f < OUTGROWN_FRAMES; f++) {
        const uint32_t set = 1 + rules_below(r, (1u << OUTGROWN_TYPES) - 1);
        const uint32_t count = 1 + rules_below(r, OUTGROWN_IDS);
        bool wrote;

        plan_forget();
        s->sent = rules_below(r, 2) * rules_below(r, OUTGROWN_SENT / 10);
        if (s->many && f == 1)
            s->sent = s->spans / 16 + rules_below(r, 3);
        wrote = make_table(s, set, count);
        if (is_full(s, room)) {
            seen[count_bytes(s) > room ? 0 : count_listed(s, 2) > room ? 3
                : count_listed(s, 2) + 16 * s->told > room ? 1 : 5]++;
            seen[7] += count_bytes(s) <= room && count_listed(s, 1) > room;
            seen[4] += count_bytes(s) == room + 4;
            seen[6] += count_listed(s, 2) + 16 * s->told + 4 * s->sent <= room;
            return (judge_stop(s, room, t));
        }
        if (!wrote || bridge_run_phase(s->w.h.w, "update"))
            return (kept_fail(t, "spans of %u bytes with %u free: %s",
                s->spans, room, plan_heard.error));
        if (!judge_runs(s, t) || !judge_tables(s, t))
            return (false);
    }
    seen[2]++;
    return (true);
}

bool rules_outgrown(rules_try_t *t)
{
    static outgrown_t s;
    static uint32_t seen[8];
    rules_rng_t r = { t->seed ^ 0x9b05688c2b3e6c1full };
    bool ok = true;

    for (uint32_t i = 0; ok && i < 48; i++) {
        const uint32_t room = i % 8 ? 4 * (1 + rules_below(&r, 80)) : 2400;
        uint32_t least;

        s = (outgrown_t){ .w = { .wide = true, .set = keep_tables },
            .fails = rules_below(&r, 2) != 0, .many = i % 8 == 0 };
        for (uint32_t n = 0; n < OUTGROWN_SYSTEMS; n++)
            s.mask[n] = 1 + rules_below(&r, (1u << OUTGROWN_TYPES) - 1);
        ok = !plan_open(&s.w);
        least = ok ? find_least(&s) : 0;
        ok = (least && !load(&s, least + room)) || kept_fail(t, "no world "
            "with %u bytes and %u more: %s", least, room, plan_heard.error);
        ok = ok && grow(&s, &r, room, seen, t);
        plan_close(&s.w);
    }
    rules_need("a module that its tables stop", seen[0]);
    rules_need("a module that its triggers stop", seen[1]);
    rules_need("a module that its messages stop", seen[5]);
    rules_need("a module that too many small messages stop", seen[6]);
    rules_need("a module that the ids of a target term stop", seen[3]);
    rules_need("spans where no list of a target term fits", seen[7]);
    rules_need("spans that fit but for the 4 bytes to round them", seen[4]);
    rules_need("a module that each table leaves in its spans", seen[2]);
    return (ok);
}
