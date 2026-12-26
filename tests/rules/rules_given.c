/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_kept.h"

/*
** The settings of a module are the value of a singleton. An observer hears of
** them as of a value that a barrier attaches: docs/extern/bridge_abi.h.md,
** *observe*. The module sees knows each singleton, and stays. An entity comes
** and goes between them with a type that a singleton can not have.
*/
constexpr uint32_t GIVEN_TYPES = 3;
constexpr uint32_t GIVEN_WATCHERS = 4;
constexpr uint32_t GIVEN_TURNS = 96;

static const char SEES[] = "pa:sees@0.1.0";
static const char *const OWNS[2] = { "pa:owns@0.1.0", "pa:next@0.1.0" };
static const char *const FILES[2] = { "planned-two", "planned-three" };
static const char *const NAMES[GIVEN_TYPES] = { "pa:Set", "pa:One",
    "pa:Two" };

/* No term of pa:Row, or 1 that is optional or not. */
static const char *const ROWS[3] = { "", ",3.1.3", ",3.1.2" };

typedef struct {
    plan_world_t w;
    uint64_t row;
    uint32_t events[GIVEN_WATCHERS];
    uint32_t terms[GIVEN_WATCHERS];
    uint32_t has;
    bool owned;
    uint32_t owner;
    uint32_t gives;
    uint32_t passes;
} given_t;

static void add_set(plan_t *p)
{
    plan_add(p, "t 1 %u 12 4 pa:Set { bridge_text_t plan[1]; uint32_t v; }",
        BRIDGE_SINGLETON);
}

/* Each observer has 1 to 3 terms, in the order of the types. */
static bool open_world(given_t *s, rules_rng_t *r)
{
    const plan_module_t m = { .identity = SEES, .file = "planned" };
    char text[40];
    plan_t p = {};
    int at;

    *s = (given_t){ .w = { .wide = rules_below(r, 2) } };
    add_set(&p);
    for (uint32_t k = 1; k < GIVEN_TYPES; k++)
        plan_add(&p, "t 1 %u 4 4 %s { uint32_t v; }", BRIDGE_SINGLETON,
            NAMES[k]);
    plan_add(&p, "t 1 %u 4 4 pa:Row { uint32_t v; }", BRIDGE_TABLE);
    for (uint32_t i = 0; i < GIVEN_WATCHERS; i++) {
        s->events[i] = 1 + rules_below(r, 7);
        s->terms[i] = 1 + rules_below(r, 7);
        at = 0;
        for (uint32_t k = 0; k < GIVEN_TYPES; k++)
            if (s->terms[i] >> k & 1)
                at += snprintf(text + at, sizeof(text) - (size_t)at,
                    "%s%u.1.%u", at ? "," : "", k, BRIDGE_AND);
        plan_add(&p, "o %u %s%s - - -", s->events[i], text,
            ROWS[rules_below(r, 3)]);
    }
    return (!plan_open(&s->w) && !plan_load(&s->w, &p, &m));
}

/* What observer i hears of index 0, which had the types of was. */
static uint32_t get_events(const given_t *s, uint32_t i, uint32_t was,
    uint32_t attached)
{
    const uint32_t terms = s->terms[i];
    const bool before = (was & terms) == terms;
    const bool now = (s->has & terms) == terms;
    uint32_t events = now && !before ? BRIDGE_ON_ENTER : 0;

    if (before && !now)
        events = BRIDGE_ON_LEAVE;
    if (now && attached & terms)
        events |= BRIDGE_ON_ATTACH;
    return (events & s->events[i]);
}

static bool judge(given_t *s, uint32_t was, uint32_t attached,
    rules_try_t *t)
{
    char text[8] = "told a";
    uint32_t want;
    uint32_t got;

    for (uint32_t i = 0; i < GIVEN_WATCHERS; i++) {
        text[5] = (char)('a' + i);
        want = get_events(s, i, was, attached);
        got = 0;
        for (uint32_t k = 0; k < plan_heard.count && k < PLAN_HEARD; k++)
            if (!strcmp(plan_heard.r[k].text, text))
                got = got * 8 + plan_heard.r[k].arg[0];
        if (got != want)
            return (kept_fail(t, "observer %u with the terms %x hears %x of "
                "%x after %x, and the model says %x", i, s->terms[i], got,
                s->has, was, want));
    }
    return (true);
}

/* Writes a singleton, or takes it away. */
static bool edit(given_t *s, uint32_t k, uint32_t *attached)
{
    static const uint32_t zero[3];
    const bool gone = s->has >> k & 1;
    const bridge_edit_t e = { gone ? BRIDGE_EDIT_DETACH : BRIDGE_EDIT_ATTACH,
        plan_find_type(s->w.h.w, NAMES[k]), 0, gone ? nullptr : zero };

    s->has ^= 1u << k;
    *attached = gone ? 0 : 1u << k;
    return (!bridge_write(s->w.h.w, SEES, &e, 1));
}

/* An entity with a row comes, or it goes. No observer hears of it. */
static bool turn_row(given_t *s)
{
    static const uint32_t zero;
    bridge_edit_t e = { BRIDGE_EDIT_DESTROY, 0, s->row, nullptr };

    s->row = 0;
    if (e.id)
        return (!bridge_write(s->w.h.w, SEES, &e, 1));
    if (bridge_spawn(s->w.h.w, SEES, &s->row, 1))
        return (false);
    e = (bridge_edit_t){ BRIDGE_EDIT_ATTACH, plan_find_type(s->w.h.w,
        "pa:Row"), s->row, &zero };
    return (!bridge_write(s->w.h.w, SEES, &e, 1));
}

/* The next owner loads with its settings. */
static bool give_set(given_t *s, uint32_t *attached)
{
    plan_module_t m = { .config = "pa:Set" };
    plan_t p = {};

    s->owner = !s->owner;
    m.identity = OWNS[s->owner];
    m.file = FILES[s->owner];
    add_set(&p);
    *attached = 1;
    s->has |= 1;
    s->gives++;
    return (!plan_load(&s->w, &p, &m));
}

/*
** An owner comes with its settings, or it goes and its value stays. Or the
** owner has a reload that declares no settings. The type is free then, so
** another module takes it for its settings while the first one is there.
*/
static bool turn_owner(given_t *s, bool pass, uint32_t *attached)
{
    const char *was = OWNS[s->owner];
    const plan_module_t m = { .identity = was, .file = FILES[s->owner],
        .reload = true };
    const plan_t p = {};

    if (!s->owned) {
        s->owned = true;
        return (give_set(s, attached));
    }
    s->owned = pass;
    s->passes += pass;
    if (pass && (plan_load(&s->w, &p, &m) || !give_set(s, attached)))
        return (false);
    return (!bridge_unload(s->w.h.w, was));
}

bool rules_given(rules_try_t *t)
{
    static given_t s;
    static uint32_t gives;
    static uint32_t passes;
    rules_rng_t r = { t->seed ^ 0x6a09e667f3bcc909ull };
    bool ok = open_world(&s, &r) || kept_fail(t, "no world: %s",
        plan_heard.error);

    for (uint32_t i = 0; ok && i < GIVEN_TURNS; i++) {
        const uint32_t was = s.has;
        const uint32_t k = rules_below(&r, GIVEN_TYPES + 4);
        uint32_t attached = 0;

        plan_forget();
        ok = ((k < GIVEN_TYPES ? edit(&s, k, &attached)
            : k < GIVEN_TYPES + 2 ? turn_row(&s) : turn_owner(&s,
            rules_below(&r, 2) != 0, &attached))
            && !bridge_run_phase(s.w.h.w, "update")) || kept_fail(t,
            "turn %u is refused: %s", i, plan_heard.error);
        ok = ok && judge(&s, was, attached, t);
    }
    plan_close(&s.w);
    rules_need("settings that observers hear of", gives += s.gives);
    rules_need("settings that go to another module", passes += s.passes);
    return (ok);
}
