/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "rules_entered.h"
#include "rules_texts.h"

static const char PINNED[] = "refused: module 'pa:one@0.1.0' is pinned to "
    "the thread that loaded it, and this call comes from another";
static const char STOPPED[] = "the world has stopped: module 'test:bad@0.1.0'"
    " failed and its on_error is fail";

typedef struct {
    plan_world_t w;
    const entered_fn_t *f;
    alignas(8) uint8_t room[ENTERED_ROOM];
    int64_t got;
} held_t;

static void call(void *arg)
{
    held_t *s = arg;

    memset(s->room, ENTERED_FILL, ENTERED_ROOM);
    s->got = s->f->call(s->w.h.w, s->room, 0);
}

static void call_apart(void *arg)
{
    texts_call_here();
    call(arg);
}

/* A world of 1 module, which is pinned, or has a system that is. */
static bool open_world(held_t *s, bool whole, rules_try_t *t)
{
    const plan_module_t m = { .identity = ENTERED_ME, .file = "planned",
        .pinned = whole };
    plan_t p = {};

    *s = (held_t){ .w = { .wide = true } };
    plan_add(&p, "t 1 %u 4 4 pa:T { uint32_t v; }", BRIDGE_TABLE);
    plan_add(&p, "k update %u 0.1.1 - -", whole ? BRIDGE_RUN_SHARED
        : BRIDGE_RUN_PINNED);
    return ((!plan_open(&s->w) && !plan_load(&s->w, &p, &m))
        || kept_fail(t, "no world: %s", plan_heard.error));
}

/* A load that fails stops the world, by the on_error of its module. */
static bool stop(held_t *s, rules_try_t *t)
{
    bridge_artifact_t a;

    host_state_guarded(&a, "test:bad@0.1.0", "noshutdown");
    a.cfg.on_error = BRIDGE_FAIL;
    return (bridge_load(s->w.h.w, &a) == 1 || kept_fail(t, "the module that "
        "stops the world loads"));
}

/* A call that Bridge refuses says 1 text, and writes in no room. */
static bool judge(held_t *s, const char *says, bool refused, rules_try_t *t)
{
    const int64_t want = s->f->kind == GIVES_1 ? 1 : -1;
    uint32_t i = 0;

    while (i < ENTERED_ROOM && s->room[i] == ENTERED_FILL)
        i++;
    if (!refused)
        return (!plan_said(says) || kept_fail(t, "%s is refused: %s",
            s->f->name, plan_heard.error));
    return ((s->got == want && i == ENTERED_ROOM && plan_heard.count == 1
        && !strcmp(plan_heard.error, says)) || kept_fail(t, "%s gives %lld, "
        "and says \"%s\", and not \"%s\"", s->f->name, (long long)s->got,
        plan_heard.error, says));
}

/*
** The backend holds 1 instance, so a reload that fails stops the module and
** takes its systems. No thread holds the world then.
*/
static bool let_go(held_t *s, rules_try_t *t)
{
    const plan_module_t m = { .identity = ENTERED_ME, .file = "missing",
        .reload = true };
    const plan_t p = {};

    return (plan_load(&s->w, &p, &m) == 1 || kept_fail(t, "a reload with no "
        "file works"));
}

/*
** Each function, on another thread if apart, and the world is as it was after
** those that are refused: as a thread holds it, or as it stopped.
*/
static bool try_each(held_t *s, bool apart, bool held, rules_try_t *t)
{
    const enum entered_check least = held ? HELD : BOTH;
    const uint32_t loaded = (uint32_t)bridge_list_modules(s->w.h.w, nullptr,
        0);
    host_thread_t thread = { .run = call_apart, .arg = s };
    const entered_fn_t *functions;
    const uint32_t count = entered_list(&functions);
    bool ok = true;

    for (uint32_t i = 0; ok && i < count; i++) {
        s->f = &functions[i];
        if (!held && !strcmp(s->f->name, "bridge_destroy"))
            continue;
        plan_forget();
        if (apart) {
            host_thread_start(&thread);
            host_thread_join(&thread);
        } else {
            call(s);
        }
        ok = judge(s, held ? PINNED : STOPPED, s->f->check >= least, t);
    }
    return (ok && ((uint32_t)bridge_list_modules(s->w.h.w, nullptr, 0)
        == loaded || kept_fail(t, "a refused call changed the modules")));
}

/* A name with no version is that of the module, but not of 1 beside it. */
static bool try_names(held_t *s, rules_try_t *t)
{
    static const char *const NAMES[3] = { "test:ba", "test:bads",
        "test:bad" };
    static const char *const SAYS[3] = { STOPPED, STOPPED,
        "no module 'test:bad' is loaded, so none is unloaded" };

    for (uint32_t i = 0; i < 3; i++) {
        plan_forget();
        if (bridge_unload(s->w.h.w, NAMES[i]) != 1 || plan_heard.count != 1
            || strcmp(plan_heard.error, SAYS[i]))
            return (kept_fail(t, "an unload of '%s' in a stopped world says "
                "\"%s\", and not \"%s\"", NAMES[i], plan_heard.error,
                SAYS[i]));
    }
    return (true);
}

bool entered_try_held(uint64_t seed, rules_try_t *t)
{
    static held_t s;
    uint64_t sums[2] = {};
    const bool whole = seed % 2;
    bool ok = open_world(&s, whole, t);

    if (ok)
        (void)bridge_checksum(s.w.h.w, &sums[0]);
    ok = ok && try_each(&s, true, true, t);
    if (ok)
        (void)bridge_checksum(s.w.h.w, &sums[1]);
    if (ok && sums[0] != sums[1])
        ok = kept_fail(t, "a refused call changed the world");
    ok = ok && (whole || let_go(&s, t)) && stop(&s, t)
        && try_each(&s, !whole, false, t) && try_names(&s, t);
    plan_close(&s.w);
    return (ok);
}
