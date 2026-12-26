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

typedef struct {
    bool wants[BACKED_DEMANDS];
    bool fixed;
} backed_wants_t;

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
}

static bool run(plan_world_t *w, const char *identity, rules_try_t *t)
{
    plan_forget();
    return ((!bridge_run_phase(w->h.w, "update") && plan_count_said("ran",
        identity) == 1) || kept_fail(t, "%s does not run: %s", identity,
        plan_heard.error));
}

/* A list that names a module 2 times is refused, and then 1 reload is not. */
static bool try_again(backed_t *b, plan_world_t *w, const plan_t *p,
    const plan_module_t *m, uint32_t can, rules_try_t *t)
{
    static plan_stated_t s;
    bridge_artifact_t twice[2];

    plan_state(&s, w, p, m);
    twice[0] = s.a;
    twice[1] = s.a;
    snprintf(b->says, sizeof(b->says), "module '%s' is not reloaded: %s",
        m->identity, can & BACKED_SIDE ? "the group names it twice"
        : "a group needs every module on a backend that reloads side by "
        "side");
    if (bridge_reload(w->h.w, twice, 2) != 1 || !plan_said(b->says))
        return (kept_fail(t, "a list of 2 says \"%s\", and not \"%s\"",
            plan_heard.error, b->says));
    if (!run(w, m->identity, t))
        return (false);
    return ((!bridge_reload(w->h.w, twice, 1) || kept_fail(t, "%s is not "
        "reloaded: %s", m->identity, plan_heard.error))
        && run(w, m->identity, t));
}

static bool judge(backed_t *b, plan_world_t *w, const char *identity,
    int got, rules_try_t *t)
{
    if ((got != 0) != (b->says[0] != '\0'))
        return (kept_fail(t, "%s %s, and the model says \"%s\": %s", identity,
            got ? "is refused" : "loads", b->says, plan_heard.error));
    if (got)
        return (plan_said(b->says) || kept_fail(t, "%s says \"%s\", and not "
            "\"%s\"", identity, plan_heard.error, b->says));
    return (run(w, identity, t));
}

/* A backend that defines no entry for a module: the module does not load. */
static bool try_undefined(plan_world_t *w, const plan_t *p, rules_try_t *t)
{
    static const char SAYS[] = "module 'test:undefined@0.1.0' did not load: "
        "the tests' backend defines no entry 'declare' for this module";
    backed_wants_t x = {};
    const plan_module_t m = { .identity = "test:undefined@0.1.0",
        .file = "undefined", .state = state, .ud = &x };

    plan_forget();
    return ((plan_load(w, p, &m) == 1 && plan_said(SAYS) && bridge_list_modules(
        w->h.w, nullptr, 0) == 0) || kept_fail(t, "a module with no entries "
        "says \"%s\"", plan_heard.error));
}

/* Modules with drawn demands, 1 after the other, on a backend that can can. */
bool backed_try_modules(backed_t *b, uint32_t can, rules_try_t *t)
{
    static const char *const NAMES[BACKED_MODULES] = { "pa:one@0.1.0",
        "pb:two@0.1.0", "pa:three@0.1.0" };
    plan_world_t w = { .h = b->h };
    plan_t p = {};
    bool ok = true;

    plan_add(&p, "s update - - -");
    for (uint32_t i = 0; ok && i < BACKED_MODULES; i++) {
        backed_wants_t x = { .fixed = rules_below(&b->r, 3) == 0 };
        const plan_module_t m = { .identity = NAMES[i], .file = "planned",
            .state = state, .ud = &x };

        for (uint32_t k = 0; k < BACKED_DEMANDS; k++)
            x.wants[k] = rules_below(&b->r, 4) == 0;
        expect(b, &x, can);
        plan_forget();
        ok = judge(b, &w, NAMES[i], plan_load(&w, &p, &m), t);
        if (!ok || b->says[0])
            continue;
        ok = !x.wants[6] || try_again(b, &w, &p, &m, can, t);
        ok = ok && (!bridge_unload(w.h.w, NAMES[i]) || kept_fail(t, "%s does "
            "not unload: %s", NAMES[i], plan_heard.error));
    }
    return (ok && try_undefined(&w, &p, t));
}
