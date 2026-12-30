/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_entered.h"
#include "rules_kept.h"

/*
** The result of a call tells what it did, and not that its last barrier
** stopped the world: docs/extern/bridge.h.md, *How a host learns of a stop*.
** An observer of a module of BRIDGE_FAIL fails when it hears that barrier.
*/
enum stops_call : uint32_t {
    BY_LOAD,
    BY_RELOAD,
    BY_GROUP,
    BY_UNLOAD,
    BY_WRITE,
    STOPS_CALLS
};

static const char BASE[] = "pa:base@0.1.0";
static const char *const ME[2] = { "pb:two@0.1.0", "pc:three@0.1.0" };
static const char *const FILES[2] = { "planned-two", "planned-three" };
static const char *const TYPE[1] = { "pa:T" };
static const char STOPPED[] = "the world has stopped: module 'pd:bad@0.1.0' "
    "was stopped and its on_error is fail";

static const char BAD[] = "pd:bad@0.1.0";

/* With acts, its init gives the type to a new entity. */
static int load_me(plan_world_t *w, uint32_t i, bool reload, bool acts)
{
    const plan_module_t m = { .identity = ME[i], .file = FILES[i],
        .grants = TYPE, .grant_count = 1, .guarded = true,
        .reload = reload };
    plan_t p = {};

    plan_add(&p, "f pa:T 4");
    if (acts)
        plan_add(&p, "e 7 0 1 4 0 -");
    return (plan_load(w, &p, &m));
}

static int reload_both(plan_world_t *w)
{
    plan_module_t m[2];
    plan_t p[2] = {};

    for (uint32_t i = 0; i < 2; i++) {
        plan_add(&p[i], "f pa:T 4");
        plan_add(&p[i], "e 7 0 1 4 0 -");
        m[i] = (plan_module_t){ .identity = ME[i], .file = FILES[i],
            .grants = TYPE, .grant_count = 1, .guarded = true,
            .reload = true };
    }
    return (plan_reload(w, p, m, 2));
}

static bool open_world(plan_world_t *w, enum stops_call call)
{
    const plan_module_t base = { .identity = BASE, .file = "planned" };
    const plan_module_t bad = { .identity = BAD,
        .file = "planned-four", .reads = TYPE, .read_count = 1,
        .failures = 1, .guarded = true, .fails = true };
    plan_t p[2] = {};
    bool ok;

    plan_add(&p[0], "t 1 1 4 4 pa:T { uint32_t v; }");
    plan_add(&p[1], "f pa:T 4");
    plan_add(&p[1], "o %u 0.1.1 - - -", (uint32_t)(call == BY_UNLOAD
        ? BRIDGE_ON_LEAVE : BRIDGE_ON_ENTER));
    plan_add(&p[1], "r 1 0 1");
    ok = !plan_open(w) && !plan_load(w, &p[0], &base) && !plan_load(w, &p[1],
        &bad);
    for (uint32_t i = 0; ok && i < 2 && call != BY_LOAD; i++)
        ok = !load_me(w, i, false, call == BY_UNLOAD && !i);
    return (ok);
}

static int make_call(plan_world_t *w, enum stops_call call)
{
    static const uint32_t zero;
    bridge_edit_t e = { .kind = BRIDGE_EDIT_ATTACH, .value = &zero };

    if (call == BY_LOAD)
        return (load_me(w, 0, false, true));
    if (call == BY_RELOAD)
        return (load_me(w, 0, true, true));
    if (call == BY_GROUP)
        return (reload_both(w));
    if (call == BY_UNLOAD)
        return (bridge_unload(w->h.w, BASE));
    e.type = plan_find_type(w->h.w, TYPE[0]);
    return (bridge_spawn(w->h.w, BASE, &e.id, 1) || bridge_write(w->h.w, BASE,
        &e, 1));
}

/*
** A stopped world refuses a group without the module that stopped it. It takes one
** that has it, first or last, and then runs on. The type is gone after an unload.
*/
static bool try_group(plan_world_t *w, enum stops_call call, uint32_t first,
    rules_try_t *t)
{
    plan_module_t m[2];
    plan_t p[2] = {};

    for (uint32_t i = 0; i < 2; i++) {
        const bool bad = i == first;

        if (call != BY_UNLOAD)
            plan_add(&p[i], "f pa:T 4");
        m[i] = (plan_module_t){ .identity = bad ? BAD : ME[0],
            .file = bad ? "planned-four" : FILES[0], .grants = TYPE,
            .grant_count = !bad, .reads = TYPE, .read_count = bad,
            .failures = bad, .guarded = true, .fails = bad, .reload = true };
    }
    plan_forget();
    if (call != BY_LOAD && (reload_both(w) != 1
        || strcmp(plan_heard.error, STOPPED)))
        return (kept_fail(t, "a stopped world does not refuse a group: \"%s\"",
            plan_heard.error));
    plan_forget();
    return ((!plan_reload(w, p, m, 2) && !bridge_run_phase(w->h.w, "update"))
        || kept_fail(t, "a group with the module that stopped the world is "
        "refused, or the world does not go on: \"%s\"", plan_heard.error));
}

bool entered_try_stops(uint64_t seed, rules_try_t *t)
{
    const enum stops_call call = (enum stops_call)(seed % STOPS_CALLS);
    plan_world_t w = {};
    bool ok = open_world(&w, call) || kept_fail(t, "no world: %s",
        plan_heard.error);
    int got = -1;
    bool said;

    plan_forget();
    if (ok)
        got = make_call(&w, call);
    said = plan_count_said(STOPPED, "") == 1;
    plan_forget();
    if (ok && (got || !said || bridge_run_phase(w.h.w, "update") != 1
        || strcmp(plan_heard.error, STOPPED)))
        ok = kept_fail(t, "call %u whose barrier stops the world gives %d, "
            "%s the stop, and the next phase says \"%s\"", (uint32_t)call,
            got, said ? "says" : "does not say", plan_heard.error);
    ok = ok && try_group(&w, call, (uint32_t)(seed / STOPS_CALLS % 2), t);
    plan_close(&w);
    return (ok);
}
