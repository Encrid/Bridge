/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "refuser/refuser_calls.h"
#include "rules_plan.h"
#include "rules_refused.h"

static const char A_ID[] = "a:a@0.1.0";
static const char A_NEXT[] = "a:a@0.2.0";
static const char B_ID[] = "b:b@0.1.0";
static const char T_ID[] = "t:t@0.1.0";
static const char SPLIT_ID[] = "sliced:sliced@0.1.0";
static const char *const GONE[1] = { "none:Gone.x" };
static const char *const LOST[1] = { "a:Row.n" };

enum { LOAD_TWICE, LOAD_NAME, LOAD_SHARE, LOAD_LOSS, LOAD_CONFIG,
    LOAD_SPANS, LOAD_TINY, LOAD_RANGE, LOAD_ENTITIES, LOAD_SPLIT, LOAD_COPY,
    LOAD_SHUTDOWN, LOAD_SETTINGS, LOAD_HEAP, LOAD_INIT,
    LOAD_RELOAD, LOAD_BLIND, LOAD_GHOST, LOAD_LONE };

static void lose(bridge_artifact_t *a, const char *const *names)
{
    a->cfg.losses = names;
    a->cfg.loss_count = 1;
}

/* A module of 3 slices, which fills bytes of its arena before it fails. */
static void state_split(bridge_artifact_t *a, const char *identity,
    const char *file)
{
    host_state_guarded(a, identity, file);
    a->cfg.split = 3;
    a->cfg.spawns = 40;
    a->cfg.persistent = 8192;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
    lose(a, GONE);
}

/* Gives a text that is longer than the heap to the singleton of t. */
static void state_text(bridge_artifact_t *a)
{
    static char text[70'000];
    static const bridge_setting_t name = { .key = "name",
        .kind = BRIDGE_STRING, .v = { .s = text } };

    memset(text, 'x', sizeof(text) - 1);
    a->cfg.scratch = 1 << 18;
    a->cfg.config = "t:One";
    a->cfg.settings = &name;
    a->cfg.setting_count = 1;
}

/*
** The span region has no room for the head of its share, nor for a trigger. It
** ends the private memory at the end of a page of each system, so a write past
** it ends the program: docs/extern/bridge_abi.h.md, *The span
** region*.
*/
static int load_tiny(bridge_world_t *w)
{
    const plan_module_t m = { .identity = T_ID, .file = "planned" };
    const plan_world_t none = {};
    plan_stated_t s;
    plan_t p = {};

    plan_add(&p, "t 1 1 4 4 t:Row { uint32_t v; }");
    plan_add(&p, "o 1 0.1.1 - - -");
    plan_state(&s, &none, &p, &m);
    s.a.cfg.persistent = 4096;
    s.a.cfg.log_ring = sizeof(bridge_log_record_t);
    s.a.cfg.spans = 4;
    s.a.cfg.scratch = (1 << 16) - BRIDGE_HEADER_SPLIT - s.a.cfg.log_ring - 8;
    return (bridge_load(w, &s.a));
}

/* A module that starts and works well, with 1 fault in its config. */
static bool try_load(refused_t *x)
{
    const refused_given_t bad = { .refuse = true };
    const uint32_t kind = x->k->arg;
    bridge_artifact_t a;

    if (kind == LOAD_TINY)
        return (load_tiny(x->s.h.w));
    refused_state(&a, kind == LOAD_TWICE ? A_ID : T_ID, "refuser", &bad);
    a.cfg.persistent = kind == LOAD_SHARE ? 1 << 16 : 4096;
    if (kind == LOAD_NAME)
        a.cfg.identity = nullptr;
    if (kind == LOAD_LOSS)
        lose(&a, GONE);
    if (kind == LOAD_CONFIG)
        a.cfg.config = "t:Gone";
    if (kind == LOAD_SETTINGS)
        a.cfg.config = "t:One";
    if (kind == LOAD_HEAP)
        state_text(&a);
    if (kind == LOAD_SPANS)
        a.cfg.spans = 64;
    if (kind == LOAD_ENTITIES)
        a.cfg.spawns = REFUSED_ENTITIES;
    if (kind == LOAD_RANGE)
        refused_state(&a, "few:few@0.1.0", "refuser-few", &bad);
    if (kind == LOAD_SPLIT || kind == LOAD_COPY || kind == LOAD_BLIND)
        state_split(&a, kind == LOAD_SPLIT ? "sliced:other@0.1.0"
            : "sliced:third@0.1.0", kind == LOAD_SPLIT ? "sliced-fill"
            : kind == LOAD_COPY ? "sliced-copy-fails" : "sliced-blind");
    if (kind == LOAD_SHUTDOWN || kind == LOAD_INIT || kind == LOAD_RELOAD)
        host_state_guarded(&a, T_ID, kind == LOAD_INIT ? "noinit"
            : kind == LOAD_RELOAD ? "noreload" : "noshutdown");
    if (kind >= LOAD_GHOST)
        host_state_guarded(&a, T_ID, kind == LOAD_LONE ? "mover-lone"
            : "shutdown-ghost");
    return (bridge_load(x->s.h.w, &a));
}

enum { AGAIN_NAME, AGAIN_OFF, AGAIN_LESS, AGAIN_SHARE, AGAIN_LOSS,
    AGAIN_ROWS, AGAIN_HOME, AGAIN_SPLIT, AGAIN_ROOM, AGAIN_APART, AGAIN_TABLES };

static bool try_reload(refused_t *x)
{
    const refused_given_t bad = { .refuse = true };
    const uint32_t kind = x->k->arg;
    bridge_artifact_t a;

    refused_state(&a, kind == AGAIN_NAME ? T_ID : A_ID, kind == AGAIN_ROWS
        ? "refuser-lean" : kind == AGAIN_ROOM ? "refuser-wide" : kind >= AGAIN_APART
        ? "refuser-apart" : "refuser-a",
        &bad);
    a.cfg.persistent = kind == AGAIN_LESS ? 4096 : kind == AGAIN_SHARE
        ? 1 << 16 : 12288;
    if (kind == AGAIN_TABLES && !refused_is_full(x))
        return (false);
    if (kind == AGAIN_HOME)
        host_state_plain(&a, A_ID, nullptr);
    if (kind == AGAIN_OFF)
        a.cfg.identity = REFUSED_ME;
    if (kind == AGAIN_LOSS)
        lose(&a, GONE);
    if (kind == AGAIN_SPLIT)
        state_split(&a, SPLIT_ID, "sliced-fill");
    return (bridge_reload(x->s.h.w, &a, 1));
}

enum { GROUP_NONE, GROUP_TWICE, GROUP_VERSION, GROUP_LAST, GROUP_BUILT,
    GROUP_SPLIT, GROUP_GONE };

/* The first module of the group starts, and then the module b fails. */
static bool try_group(refused_t *x)
{
    const uint32_t kind = x->k->arg;
    const refused_given_t good = {};
    const refused_given_t bad = { .refuse = true, .call = kind == GROUP_LAST
        || kind == GROUP_SPLIT ? REFUSER_STATUS : REFUSER_CONFLICT };
    bridge_artifact_t a[2];

    refused_state(&a[0], A_ID, "refuser-lean", &good);
    refused_state(&a[1], kind == GROUP_TWICE ? A_ID : kind == GROUP_VERSION
        ? A_NEXT : B_ID, "refuser-b", &bad);
    a[0].cfg.persistent = 12288;
    a[1].cfg.persistent = 12288;
    if (kind == GROUP_GONE)
        a[1].cfg.identity = T_ID;
    lose(&a[0], LOST);
    if (kind == GROUP_SPLIT) {
        state_split(&a[0], SPLIT_ID, "sliced-fill");
        a[0].cfg.loss_count = BRIDGE_NONE;
    }
    return (bridge_reload(x->s.h.w, a, kind == GROUP_NONE ? 0 : 2));
}

#define LOAD(name, says, at) \
    { "load-" name, "bridge_load", says, try_load, at, REFUSED_NOW }
#define RELOAD(name, says, run, at) \
    { "reload-" name, "bridge_reload", says, run, at, REFUSED_FRAME }

static const refused_trial_t LOADS[] = {
    LOAD("twice", "is loaded already", LOAD_TWICE),
    LOAD("name", "a module with no identity", LOAD_NAME),
    LOAD("share", "left of [budget] persistent", LOAD_SHARE),
    LOAD("loss", "it accepts the loss of", LOAD_LOSS),
    LOAD("config", "which is not a struct its init", LOAD_CONFIG),
    LOAD("spans", "do not hold a column_base", LOAD_SPANS),
    LOAD("range", "the free ids of [ranges]", LOAD_RANGE),
    LOAD("entities", "do not fit under [budget]", LOAD_ENTITIES),
    LOAD("split", "it accepts the loss of", LOAD_SPLIT),
    LOAD("copy", "its copy into worker 1 failed: the module asks it to fail",
        LOAD_COPY),
    LOAD("blind", "no exported function 'walk'", LOAD_BLIND),
    LOAD("tiny", "do not hold a column_base", LOAD_TINY),
    LOAD("shutdown", "no exported function 'module_shutdown'",
        LOAD_SHUTDOWN),
    LOAD("init", "no exported function 'module_init'", LOAD_INIT),
    LOAD("reload", "no exported function 'module_reload'", LOAD_RELOAD),
    LOAD("ghost", "no exported function 'module_ghost'", LOAD_GHOST),
    LOAD("lone", "it was not handed both memories", LOAD_LONE),
    LOAD("heap", "has no room for them", LOAD_HEAP),
    LOAD("settings", "has no field of that name", LOAD_SETTINGS),
    RELOAD("name", "nothing of that name", try_reload, AGAIN_NAME),
    RELOAD("off", "its hot_reload is false", try_reload, AGAIN_OFF),
    RELOAD("less", "a reload states less", try_reload, AGAIN_LESS),
    RELOAD("share", "left of [budget] persistent", try_reload, AGAIN_SHARE),
    RELOAD("loss", "it accepts the loss of", try_reload, AGAIN_LOSS),
    RELOAD("rows", "rows would lose", try_reload, AGAIN_ROWS),
    RELOAD("home", "a reload does not move it to 'plain'", try_reload,
        AGAIN_HOME),
    RELOAD("split", "it accepts the loss of", try_reload, AGAIN_SPLIT),
    RELOAD("room", "has no room for the rows", try_reload, AGAIN_ROOM),
    RELOAD("apart", "has no room for the rows", try_reload, AGAIN_APART),
    RELOAD("apart-next", "has no room for the rows", try_reload,
        AGAIN_APART),
    RELOAD("tables", "has no room for the rows", try_reload, AGAIN_TABLES),
    RELOAD("group-none", "the group is empty", try_group, GROUP_NONE),
    RELOAD("group-twice", "the group names it twice", try_group,
        GROUP_TWICE),
    RELOAD("group-version", "the group names it twice", try_group,
        GROUP_VERSION),
    RELOAD("group-gone", "nothing of that name", try_group, GROUP_GONE),
    RELOAD("group-last", "answered 3", try_group, GROUP_LAST),
    RELOAD("group-split", "answered 3", try_group, GROUP_SPLIT),
    RELOAD("group-built", "no module of the group", try_group, GROUP_BUILT)
};

uint32_t refused_load_trials(const refused_trial_t **trials)
{
    *trials = LOADS;
    return (sizeof(LOADS) / sizeof(*LOADS));
}
