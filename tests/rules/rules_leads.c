/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"
#include "rules_spoiled.h"

/*
** A system whose terms are sparse sets walks the smallest one, chosen again
** at each barrier, and the earliest term wins a tie. A term of a table makes
** the walk one of tables: docs/extern/bridge_abi.h.md, *bridge_term_t*. After
** 10 frames each, a reload gives other systems, and they hold no term of those
** that had their places.
*/
constexpr uint32_t LEADS_TYPES = 4;
constexpr uint32_t LEADS_TABLE = 3;
constexpr uint32_t LEADS_SYSTEMS = 3;
constexpr uint32_t LEADS_IDS = 6;
constexpr uint32_t LEADS_FRAMES = 40;
constexpr uint32_t LEADS_AGAIN = 10;
constexpr uint32_t LEADS_WORLDS = 2;

static const char ME[] = "pa:one@0.1.0";
static const char PEER[] = "pb:two@0.1.0";
static const char *const NAMES[LEADS_TYPES] = { "pa:T0", "pa:T1", "pa:T2",
    "pa:T3" };

typedef struct {
    plan_world_t w;
    uint32_t term[LEADS_SYSTEMS][LEADS_TYPES];
    uint32_t terms[LEADS_SYSTEMS];
    bool skips[LEADS_SYSTEMS];
    uint32_t keeps;
    uint32_t skipped;
    uint64_t ids[LEADS_IDS];
    uint32_t has[LEADS_IDS];
    uint32_t had[LEADS_IDS];
    bool sets;
    bool ran;
    uint32_t ties;
    uint32_t tables;
    uint32_t empties;
    uint32_t writes;
    uint32_t extras;
    uint32_t shared;
} leads_t;

/* An empty table goes at once in some worlds, so a set has no table. */
static void set_leads(host_t *h, void *ud)
{
    const leads_t *s = ud;

    h->cfg.table_keep = s->keeps;
}

/*
** The first term of some systems is of a set that no other term names, and
** selects nothing. So it leads nothing, and the module tests it for each row.
*/
static int put_extra(leads_t *s, uint32_t i, char *text, size_t room,
    rules_rng_t *r)
{
    static const uint32_t OPERS[2] = { BRIDGE_NOT, BRIDGE_OPTIONAL };
    uint32_t mask = 1u << LEADS_TABLE;
    uint32_t k = 0;

    for (uint32_t n = 0; n < s->terms[i]; n++)
        mask |= 1u << s->term[i][n];
    while (mask >> k & 1)
        k++;
    if (k >= LEADS_TABLE)
        return (0);
    s->extras++;
    return (snprintf(text, room, "%u.1.%u,", k, OPERS[rules_below(r, 2)]));
}

/*
** The terms of a system are 2 or more types, in any order. In a world of sets
** none is a type of a table, so each system chooses its lead. There a reload
** keeps the first term of each system, so that the world can take an image from
** before it.
*/
static void draw(leads_t *s, plan_t *p, rules_rng_t *r)
{
    char text[40];

    for (uint32_t k = 0; k < LEADS_TYPES; k++)
        plan_add(p, "t 1 %u 4 4 %s { uint32_t v; }", k == LEADS_TABLE
            ? BRIDGE_TABLE : BRIDGE_SPARSE_SET, NAMES[k]);
    plan_add(p, "t 1 %u 4 4 pa:By { uint32_t v; }", BRIDGE_DIRECT_INDEXED);
    plan_add(p, "l 1");
    for (uint32_t i = 0; i < LEADS_SYSTEMS; i++) {
        const uint32_t from = s->sets && s->ran ? s->term[i][0]
            : rules_below(r, LEADS_TYPES - s->sets);
        const uint32_t step = 1 + (2u - s->sets) * rules_below(r, 2);
        int at = 0;

        s->terms[i] = 2 + (!s->sets && rules_below(r, 2));
        for (uint32_t n = 0; n < s->terms[i]; n++)
            s->term[i][n] = (from + n * step) % (LEADS_TYPES - s->sets);
        if (rules_below(r, 4))
            at = put_extra(s, i, text, sizeof(text), r);
        for (uint32_t n = 0; n < s->terms[i]; n++)
            at += snprintf(text + at, sizeof(text) - (size_t)at, "%s%u.1.%u",
                n ? "," : "", s->term[i][n], BRIDGE_AND);
        s->skips[i] = rules_below(r, 2);
        plan_add(p, "n %u", s->skips[i]);
        plan_add(p, "s update %s - -", text);
    }
}

/*
** Gives a type to an entity, or takes it. Each fourth call takes 1 type from
** all of them, so the set that leads goes. Each second call writes as another
** module, so the one that walks has no work of its own at that barrier. In a
** world of sets the second call takes 1 set from all.
*/
static bool edit(leads_t *s, rules_rng_t *r, uint32_t count)
{
    const uint32_t gone = rules_below(r, s->sets && s->writes == 1
        ? LEADS_TABLE : 4 * LEADS_TYPES);
    static const uint32_t zero;
    bridge_edit_t e[LEADS_IDS * LEADS_TYPES];
    uint32_t n = 0;

    count = gone < LEADS_TYPES ? LEADS_IDS : count;
    for (uint32_t i = 0; i < count; i++) {
        const uint32_t at = gone < LEADS_TYPES ? i : rules_below(r, LEADS_IDS);
        const uint32_t k = gone < LEADS_TYPES ? gone
            : rules_below(r, LEADS_TYPES);
        const bool had = s->has[at] >> k & 1;

        if (gone < LEADS_TYPES && !had)
            continue;
        e[n++] = (bridge_edit_t){ had ? BRIDGE_EDIT_DETACH : BRIDGE_EDIT_ATTACH,
            plan_find_type(s->w.h.w, NAMES[k]), s->ids[at], had ? nullptr
            : &zero };
        s->has[at] ^= 1u << k;
    }
    return (!bridge_write(s->w.h.w, s->writes++ % 2 ? PEER : ME, e, n));
}

static uint32_t count_type(const leads_t *s, uint32_t k)
{
    uint32_t n = 0;

    for (uint32_t i = 0; i < LEADS_IDS; i++)
        n += s->has[i] >> k & 1;
    return (n);
}

/* The type of the set that leads system i, or LEADS_TABLE for tables. */
static uint32_t find_lead(leads_t *s, uint32_t i)
{
    uint32_t best = s->term[i][0];
    bool tie = false;

    for (uint32_t n = 0; n < s->terms[i]; n++) {
        const uint32_t k = s->term[i][n];

        if (k == LEADS_TABLE || best == LEADS_TABLE) {
            best = LEADS_TABLE;
            continue;
        }
        tie = tie || (n && count_type(s, k) == count_type(s, best));
        if (count_type(s, k) < count_type(s, best))
            best = k;
    }
    s->ties += tie && best != LEADS_TABLE && count_type(s, best);
    s->tables += best == LEADS_TABLE;
    return (best);
}

static const plan_record_t *find_said(uint32_t i, const char *text)
{
    const char name[] = { 's', (char)('a' + i), '\0' };

    for (uint32_t k = 0; k < plan_heard.count && k < PLAN_HEARD; k++)
        if (!strcmp(plan_heard.r[k].text, text)
            && strstr(plan_heard.r[k].system, name))
            return (&plan_heard.r[k]);
    return (nullptr);
}

/* The one span of a set has a column of the lead, and of no other type. */
static bool judge(leads_t *s, uint32_t i, rules_try_t *t)
{
    const uint32_t lead = find_lead(s, i);
    const uint32_t rows = count_type(s, lead);
    const plan_record_t *ran = find_said(i, "ran");
    const plan_record_t *led = find_said(i, "led");

    if (s->skips[i] && !rows && !ran) {
        s->skipped++;
        return (true);
    }
    if (!ran || ran->arg[0] != rows || (s->skips[i] && !rows))
        return (kept_fail(t, "system %u walks %d rows, and the model %u of "
            "%s", i, ran ? (int)ran->arg[0] : -1, rows, NAMES[lead]));
    if (lead == LEADS_TABLE || !rows)
        return (true);
    return ((ran->arg[1] == 1 && led && led->arg[0] == 1u << lead)
        || kept_fail(t, "system %u walks %u tables, the first with the types "
        "%x, and the model walks %s", i, ran->arg[1], led ? led->arg[0] : 0,
        NAMES[lead]));
}

/* A match of the host gives the entities that have each type of system i. */
static bool match(leads_t *s, uint32_t i, rules_try_t *t)
{
    bridge_system_term_t terms[LEADS_TYPES] = {};
    uint64_t ids[LEADS_IDS] = {};
    uint32_t mask = 0;
    uint32_t want = 0;
    uint32_t times = 0;
    int got;

    for (uint32_t n = 0; n < s->terms[i]; n++) {
        terms[n] = (bridge_system_term_t){ plan_find_type(s->w.h.w,
            NAMES[s->term[i][n]]), BRIDGE_READ, BRIDGE_AND, 0 };
        mask |= 1u << s->term[i][n];
        s->empties += !count_type(s, s->term[i][n]) && n && count_type(s,
            s->term[i][0]) && !(mask >> LEADS_TABLE);
    }
    got = bridge_match(s->w.h.w, &(bridge_match_t){ terms, s->terms[i], 0 },
        ids, LEADS_IDS);
    for (uint32_t k = 0; k < LEADS_IDS; k++) {
        if ((s->has[k] & mask) != mask)
            continue;
        want++;
        for (uint32_t n = 0; n < LEADS_IDS; n++)
            times += ids[n] == s->ids[k];
        got -= times == 1;
        times = 0;
    }
    return (!got || kept_fail(t, "a match of the types %x differs in %d of "
        "%u entities", mask, got, want));
}

/*
** A match of the host walks the lead of its terms, as a system does. So it
** gives its entities in the order that a match of the lead alone gives them:
** docs/extern/bridge.h.md, *bridge_match*.
*/
static bool walk(leads_t *s, uint32_t i, rules_try_t *t)
{
    bridge_system_term_t terms[LEADS_TYPES] = {};
    bridge_system_term_t lead;
    uint64_t ids[LEADS_IDS] = {};
    uint64_t all[LEADS_IDS] = {};
    const uint32_t best = find_lead(s, i);
    uint32_t mask = 0;
    int at = 0;
    int got[2];

    for (uint32_t n = 0; n < s->terms[i]; n++) {
        terms[n] = (bridge_system_term_t){ plan_find_type(s->w.h.w,
            NAMES[s->term[i][n]]), BRIDGE_READ, BRIDGE_AND, 0 };
        mask |= 1u << s->term[i][n];
    }
    lead = (bridge_system_term_t){ plan_find_type(s->w.h.w, NAMES[best]),
        BRIDGE_READ, BRIDGE_AND, 0 };
    got[0] = bridge_match(s->w.h.w, &(bridge_match_t){ terms, s->terms[i],
        0 }, ids, LEADS_IDS);
    got[1] = bridge_match(s->w.h.w, &(bridge_match_t){ &lead, 1, 0 }, all,
        LEADS_IDS);
    for (int n = 0; n < got[1] && n < (int)LEADS_IDS; n++)
        for (uint32_t k = 0; k < LEADS_IDS; k++)
            if (all[n] == s->ids[k] && (s->has[k] & mask) == mask
                && ids[at] == all[n])
                at++;
    s->shared += at > 1 && best != LEADS_TABLE;
    return (at == got[0] || kept_fail(t, "a match of the types %x gives %d "
        "entities, and %d in the order of %s", mask, got[0], at,
        NAMES[best]));
}

/* Each type of a set has 1, and 1 type of the world is direct-indexed. */
static bool judge_sets(const leads_t *s, rules_try_t *t)
{
    bridge_budget_t used = {};

    return ((!bridge_usage(s->w.h.w, &used, nullptr) && used.sparse_sets
        == LEADS_TABLE && used.direct_indexed == 1) || kept_fail(t, "the usage is "
        "%lld sparse sets and %lld direct-indexed", (long long)used.sparse_sets,
        (long long)used.direct_indexed));
}

/* A reload takes other systems, over the same types with the same rows. */
static bool reload(leads_t *s, rules_rng_t *r, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned",
        .reload = true };
    plan_t p = {};

    draw(s, &p, r);
    return (!plan_load(&s->w, &p, &m) || kept_fail(t, "no reload: %s",
        plan_heard.error));
}

/*
** The world takes its own image, in which no module tells of its work. A module
** whose systems choose their lead at each barrier has work all the same, also
** after a barrier that gives it nothing else to do.
*/
static bool rest(leads_t *s, rules_rng_t *r, rules_try_t *t)
{
    rules_bytes_t b = {};
    bool ok;

    if (s->writes % 2 == 0 || rules_below(r, 3))
        return (true);
    b = rules_take(s->w.h.w, -1);
    ok = b.len > 0;
    if (ok)
        spoil_note_rest(b);
    ok = (ok && !bridge_apply_image(s->w.h.w, b.at, (uint64_t)b.len)
        && !bridge_run_phase(s->w.h.w, "present"))
        || kept_fail(t, "no image without work: %s", plan_heard.error);
    s->ran = true;
    free(b.at);
    return (ok);
}

/*
** The world goes back to its image from before its first reload with the terms
** of now. A system that chooses its lead then holds whether the smallest set of
** these terms had a row in that image. Each other byte is as in the image:
** docs/extern/bridge.h.md, *bridge_apply_image*.
*/
static void tell_words(leads_t *s)
{
    uint32_t rows[LEADS_SYSTEMS];
    uint32_t has[LEADS_IDS];
    uint32_t lead;

    memcpy(has, s->has, sizeof(has));
    memcpy(s->has, s->had, sizeof(has));
    for (uint32_t i = 0; i < LEADS_SYSTEMS; i++) {
        lead = find_lead(s, i);
        rows[i] = lead == LEADS_TABLE ? UINT32_MAX : count_type(s, lead);
    }
    memcpy(s->has, has, sizeof(has));
    inputs_tell_leads(s->w.h.w, rows, LEADS_SYSTEMS);
}

static bool open_leads(leads_t *s, rules_rng_t *r, rules_try_t *t)
{
    const plan_module_t m = { .identity = ME, .file = "planned" };
    const plan_module_t peer = { .identity = PEER, .file = "planned-two",
        .grants = NAMES, .grant_count = LEADS_TYPES };
    plan_t p = {};
    plan_t finds = {};

    for (uint32_t k = 0; k < LEADS_TYPES; k++)
        plan_add(&finds, "f %s 4", NAMES[k]);
    draw(s, &p, r);
    return ((!plan_open(&s->w) && !plan_load(&s->w, &p, &m)
        && !plan_load(&s->w, &finds, &peer)
        && !bridge_spawn(s->w.h.w, ME, s->ids, LEADS_IDS) && edit(s, r,
        LEADS_IDS * 2)) || kept_fail(t, "no world: %s", plan_heard.error));
}

static bool try_leads(leads_t *s, uint32_t frames, rules_rng_t *r,
    rules_try_t *t)
{
    bool ok = open_leads(s, r, t) && judge_sets(s, t);

    memcpy(s->had, s->has, sizeof(s->had));
    for (uint32_t f = 0; ok && f < frames; f++) {
        ok = (!f || f % LEADS_AGAIN || reload(s, r, t)) && rest(s, r, t);
        plan_forget();
        ok = ok && (edit(s, r, 1 + rules_below(r, 3)) || kept_fail(t,
            "no write: %s", plan_heard.error));
        if (!s->ran)
            memcpy(s->had, s->has, sizeof(s->had));
        s->ran = true;
        ok = ok && (!bridge_run_phase(s->w.h.w, "update") || kept_fail(t,
            "no phase: %s", plan_heard.error));
        for (uint32_t i = 0; ok && i < LEADS_SYSTEMS; i++)
            ok = judge(s, i, t) && match(s, i, t) && walk(s, i, t);
    }
    if (ok)
        tell_words(s);
    plan_close(&s->w);
    return (ok);
}

/* The world of sets has 1 reload, and gives systems other sets there. */
bool rules_leads(rules_try_t *t)
{
    static leads_t s;
    static uint32_t ties;
    static uint32_t tables;
    static uint32_t skipped;
    static uint32_t empties;
    static uint32_t extras;
    static uint32_t shared;
    static uint32_t led;
    rules_rng_t r[LEADS_WORLDS] = { { t->seed ^ 0x510e527fade682d1ull },
        { t->seed ^ 0x9b05688c2b3e6c1full } };
    bool ok = true;

    for (uint32_t i = 0; ok && i < LEADS_WORLDS; i++) {
        s = (leads_t){ .w = { .set = set_leads, .ud = &s, .wide = true },
            .keeps = 1 + rules_below(&r[i], 2), .sets = i };
        ok = try_leads(&s, i ? LEADS_AGAIN + 1 : LEADS_FRAMES, &r[i], t);
        ties += s.ties;
        tables += s.tables;
        skipped += s.skipped;
        empties += s.empties;
        extras += s.extras;
        shared += s.shared;
        led += inputs_take_led();
    }
    rules_need("a tie of 2 sets with rows", ties);
    rules_need("a system with no row is skipped", skipped);
    rules_need("a walk of tables beside a set", tables);
    rules_need("a first term that selects nothing", extras);
    rules_need("a match of 2 entities in the order of a set", shared);
    rules_need("a match with a set of no entity", empties);
    rules_need("an old image whose lead has rows with other terms only", led);
    return (ok);
}
