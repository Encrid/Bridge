/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_backed.h"

constexpr uint32_t BACKED_DEMANDS = 8;
constexpr uint32_t BACKED_MODULES = 3;

/* What a config can demand, in the order that Bridge reads it. */
typedef struct {
    const char *key;
    uint32_t needs;
    int64_t much;
} backed_demand_t;

static const backed_demand_t DEMANDS[BACKED_DEMANDS] = {
    { "work_limit", 1 << 1, 10'000'000 },
    { "memory_limit", 1 << 3, 16 << 20 },
    { "element_limit", 1 << 7, 1 << 16 },
    { "init_timeout", 1 << 2, 2000 * HOST_MS },
    { "reload_timeout", 1 << 2, 2000 * HOST_MS },
    { "shutdown_timeout", 1 << 2, 2000 * HOST_MS },
    { "hot_reload", BACKED_RELOAD, 1 },
    { "split", BACKED_SIDE | BACKED_COPY, 2 }
};

/* Whether the module uses 1 more than the most of each limit, or the most. */
typedef struct {
    bool wants[BACKED_DEMANDS];
    bool over[5];
    bool fixed;
    bool lost;
} backed_wants_t;

/* The timeouts of a reload, of an init and of a shutdown are equal. */
static void add_use(plan_t *p, const backed_wants_t *x,
    const char *identity)
{
    if (x->wants[7])
        plan_add(p, "t 1 1 4 4 %.2s:R { uint32_t v; }", identity);
    plan_add(p, x->wants[7] ? "k update %u 0.1.1 - -" : "s update - - -",
        (uint32_t)BRIDGE_RUN_SPLIT);
    plan_add(p, "u %u %u %u %u %u", (uint32_t)DEMANDS[1].much + x->over[1],
        (uint32_t)DEMANDS[2].much + x->over[2], (uint32_t)DEMANDS[3].much
        + x->over[3], (uint32_t)DEMANDS[0].much + x->over[0],
        (uint32_t)DEMANDS[5].much + x->over[4]);
}

/* All of the 8 abilities, but each of them is absent 1 time in 6. */
uint32_t backed_draw_capabilities(backed_t *b)
{
    static const char *const KEYS[4] = { "capabilities", "reservation",
        "guard", "granule" };
    uint32_t can = 0;

    for (uint32_t i = 1; i <= 8; i++)
        can |= rules_below(&b->r, 6) ? 1u << i : 0;
    for (uint32_t i = 0; i < 4; i++)
        b->can[i] = (bridge_setting_t){ KEYS[i], BRIDGE_INT, {}, {} };
    b->can[0].v.i = can;
    b->can[3].v.i = rules_below(&b->r, 2) ? HOST_TESTS_GRANULE : 0;
    b->h.backends[1].settings = b->can;
    b->h.backends[1].setting_count = 4;
    return (can);
}

static void state(bridge_module_config_t *c, void *ud)
{
    const backed_wants_t *x = ud;
    int64_t *const at[6] = { &c->work_limit, &c->memory_limit,
        &c->element_limit, &c->init_timeout, &c->reload_timeout,
        &c->shutdown_timeout };

    for (uint32_t i = 0; i < 6; i++)
        *at[i] = x->wants[i] ? DEMANDS[i].much : BRIDGE_NO_LIMIT;
    c->hot_reload = x->wants[6] ? BRIDGE_TRUE : BRIDGE_FALSE;
    c->reloadable = x->fixed ? BRIDGE_FALSE : BRIDGE_TRUE;
    c->split = x->wants[7] ? 2 : 1;
    c->config = x->lost ? "pa:Nope" : c->config;
    c->spawns = x->wants[0] ? BRIDGE_NONE : 64;
}

/* The text of the refusal, or an empty one for a module that loads. */
static void expect(backed_t *b, const backed_wants_t *x, uint32_t can)
{
    b->says[0] = '\0';
    for (uint32_t i = 0; i < BACKED_DEMANDS && !b->deaf; i++)
        if (x->wants[i] && (can & DEMANDS[i].needs) != DEMANDS[i].needs) {
            snprintf(b->says, sizeof(b->says), "is refused: it states %s, "
                "which backend 'plain' cannot keep", DEMANDS[i].key);
            return;
        }
    if (x->wants[6] && x->fixed)
        snprintf(b->says, sizeof(b->says), "is refused: hot_reload is "
            "stated, and its author states it is not reloadable");
    else if (x->wants[3] && x->over[3])
        snprintf(b->says, sizeof(b->says), "trapped: the timeout passed");
    else if (x->lost)
        snprintf(b->says, sizeof(b->says), "did not load: its config is "
            "'pa:Nope', which is not a struct its init declared");
}

/* A start tells the limit of its memory and its elements, if it passes it. */
static bool grows(const backed_wants_t *x, const char *identity,
    rules_try_t *t)
{
    static const char *const SAYS[2] = { "memory", "elements" };

    for (uint32_t i = 0; i < 2; i++)
        if (plan_count_said(SAYS[i], identity) != (x->wants[1 + i]
            && x->over[1 + i]))
            return (kept_fail(t, "%s passes its limit of %s: %u, %u",
                identity, SAYS[i], x->wants[1 + i], x->over[1 + i]));
    return (true);
}

static bool run(plan_world_t *w, const backed_wants_t *x,
    const char *identity, rules_try_t *t)
{
    const bool ends = x->wants[0] && x->over[0];
    const uint32_t runs = (x->wants[7] ? 2 : 1) - ends;
    int got;

    if (!grows(x, identity, t))
        return (false);
    plan_forget();
    got = bridge_run_phase(w->h.w, "update");
    return ((!got && plan_count_said("ran", identity) == runs && (!ends
        || plan_said("trapped: the work limit is used up"))) || kept_fail(t,
        "%s does not run as its work limit tells: %s", identity,
        plan_heard.error));
}

/* A shutdown that is late traps 1 time, and the teardown goes on. */
static bool leaves(const backed_wants_t *x, bool left, const char *identity,
    rules_try_t *t)
{
    const bool late = left && x->wants[5] && x->over[4];

    return ((plan_count_said("left", identity) == left && plan_said("its "
        "shutdown trapped: the timeout passed; its teardown continues")
        == late) || kept_fail(t, "%s does not leave %s: %s", identity,
        late ? "late" : "in time", plan_heard.error));
}

/*
** The turn of the first record with the word, or the most. The library counts the
** turns of all seeds, so only the order of 2 turns has a meaning.
*/
static uint32_t find_turn(const char *word)
{
    for (uint32_t i = 0; i < plan_heard.count && i < PLAN_HEARD; i++)
        if (!strcmp(plan_heard.r[i].text, word))
            return (plan_heard.r[i].arg[0]);
    return (UINT32_MAX);
}

/*
** A list that names a module 2 times is refused, and so is a list of 2 with a
** backend that can not reload side by side. Then 1 reload is not refused, if
** its reload ends in time. A backend that can not reload side by side has shut
** the old module down before that, so the module is stopped. Else the
** shutdown comes after the reload of the new instance.
*/
static bool try_again(backed_t *b, plan_world_t *w, const plan_t *p,
    const plan_module_t *m, uint32_t can, rules_try_t *t)
{
    static plan_stated_t s;
    const backed_wants_t *x = m->ud;
    const bool late = x->wants[4] && x->over[3];
    bridge_artifact_t twice[2];

    plan_state(&s, w, p, m);
    twice[0] = s.a;
    twice[1] = s.a;
    if (!(can & BACKED_SIDE))
        twice[1].cfg.identity = "pz:none@0.1.0";
    snprintf(b->says, sizeof(b->says), "module '%s' is not reloaded: %s",
        m->identity, can & BACKED_SIDE ? "the group names it twice"
        : "a group needs every module on a backend that reloads side by "
        "side");
    plan_forget();
    if (bridge_reload(w->h.w, twice, 2) != 1 || !plan_said(b->says))
        return (kept_fail(t, "a list of 2 says \"%s\", and not \"%s\"",
            plan_heard.error, b->says));
    plan_forget();
    if (bridge_reload(w->h.w, twice, 1) != late || (late
        && !plan_said("trapped: the timeout passed")))
        return (kept_fail(t, "a reload of %s that is %s: %s", m->identity,
            late ? "late" : "in time", plan_heard.error));
    if (!leaves(x, !late || !(can & BACKED_SIDE), m->identity, t))
        return (false);
    if ((find_turn("came") < find_turn("left")) != ((can & BACKED_SIDE) != 0))
        return (kept_fail(t, "the shutdown of %s is not at its place",
            m->identity));
    if (!late || can & BACKED_SIDE)
        return (run(w, x, m->identity, t));
    plan_forget();
    return ((!bridge_run_phase(w->h.w, "update") && !plan_heard.count)
        || kept_fail(t, "%s is not stopped: %s", m->identity,
            plan_heard.error));
}

static bool judge(backed_t *b, plan_world_t *w, const plan_module_t *m,
    int got, rules_try_t *t)
{
    if ((got != 0) != (b->says[0] != '\0'))
        return (kept_fail(t, "%s %s, and the model says \"%s\": %s",
            m->identity, got ? "is refused" : "loads", b->says,
            plan_heard.error));
    if (got)
        return ((plan_said(b->says) && leaves(m->ud, strstr(b->says,
            "pa:Nope") != nullptr, m->identity, t)) || kept_fail(t, "%s says "
            "\"%s\", and not \"%s\"", m->identity, plan_heard.error, b->says));
    return (run(w, m->ud, m->identity, t));
}

/*
** A backend that defines no entry for a module, or that makes no instance of
** it as nothing answers an import: the module does not load.
*/
static bool try_strange(plan_world_t *w, const plan_t *p, bool strays,
    rules_try_t *t)
{
    const char *says = strays ? "module 'test:strange@0.1.0' did not load: "
        "nothing answers its import 'elsewhere::number'" : "module "
        "'test:strange@0.1.0' did not load: the tests' backend defines no "
        "entry 'declare' for this module";
    backed_wants_t x = {};
    const plan_module_t m = { .identity = "test:strange@0.1.0",
        .file = strays ? "stray" : "undefined", .state = state, .ud = &x };

    plan_forget();
    return ((plan_load(w, p, &m) == 1 && plan_said(says) && bridge_list_modules(
        w->h.w, nullptr, 0) == 0) || kept_fail(t, "a module with no entries "
        "or imports says \"%s\"", plan_heard.error));
}

/* Modules with drawn demands, 1 after the other, on a backend that can can. */
bool backed_try_modules(backed_t *b, uint32_t can, rules_try_t *t)
{
    static const char *const NAMES[BACKED_MODULES] = { "pa:one@0.1.0",
        "pb:two@0.1.0", "pa:three@0.1.0" };
    plan_world_t w = { .h = b->h };
    plan_t p;
    bool ok = true;
    bool gone;

    for (uint32_t i = 0; ok && i < BACKED_MODULES; i++) {
        backed_wants_t x = { .fixed = rules_below(&b->r, 3) == 0 };
        const plan_module_t m = { .identity = NAMES[i], .file = "planned",
            .state = state, .ud = &x };

        for (uint32_t k = 0; k < BACKED_DEMANDS; k++)
            x.wants[k] = rules_below(&b->r, 4) == 0;
        x.lost = rules_below(&b->r, 6) == 0;
        for (uint32_t k = 0; k < 5; k++)
            x.over[k] = rules_below(&b->r, 3) == 0;
        p = (plan_t){};
        add_use(&p, &x, NAMES[i]);
        expect(b, &x, can);
        plan_forget();
        ok = judge(b, &w, &m, plan_load(&w, &p, &m), t);
        if (!ok || b->says[0])
            continue;
        ok = !x.wants[6] || try_again(b, &w, &p, &m, can, t);
        gone = x.wants[6] && x.wants[4] && x.over[3] && !(can & BACKED_SIDE);
        plan_forget();
        ok = ok && (!bridge_unload(w.h.w, NAMES[i]) || kept_fail(t, "%s does "
            "not unload: %s", NAMES[i], plan_heard.error))
            && leaves(&x, !gone, NAMES[i], t);
    }
    p = (plan_t){};
    return (ok && backed_try_bytes(b, &w, &p, t) && try_strange(&w, &p, false, t)
        && try_strange(&w, &p, true, t));
}
