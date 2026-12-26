/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "rules_backed.h"

static uint32_t reached[BACKED_KINDS];

static bool check_said(rules_try_t *t, const char *what, const char *text)
{
    return (!strcmp(plan_heard.error, text) || kept_fail(t, "%s says \"%s\", "
        "and not \"%s\"", what, plan_heard.error, text));
}

/* A deployment that must be refused with 1 text, and keep no library. */
static bool try_refused(backed_t *b, rules_try_t *t)
{
    bridge_world_t *w = bridge_create(&b->h.cfg, plan_hear, nullptr);

    if (w) {
        (void)bridge_destroy(w);
        return (kept_fail(t, "a world with a bad backend: \"%s\"", b->says));
    }
    return (check_said(t, "a refused backend", b->says));
}

/* A library that is not there, of another ABI, or with no entry. */
static bool try_library(backed_t *b, rules_try_t *t)
{
    char *path = b->path;
    bridge_backend_t *at = &b->h.backends[rules_below(&b->r, 2)];
    const uint32_t kind = rules_below(&b->r, 3);
    const bool was = kind && host_is_library_loaded(kind == 1
        ? BRIDGE_PLAIN_OTHER_PATH : BRIDGE_HOLLOW_PATH);
    char text[256];

    backed_draw_path(b);
    if (kind)
        path = kind == 1 ? BRIDGE_PLAIN_OTHER_PATH : BRIDGE_HOLLOW_PATH;
    at->library = path;
    if (!kind)
        snprintf(text, sizeof(text), "cannot open backend library '%s'",
            path);
    else if (kind == 1)
        snprintf(text, sizeof(text), "backend library '%s' is of backend ABI "
            "2, and this is 1", path);
    else
        snprintf(text, sizeof(text), "backend library '%s' has no entry "
            "'backend_create'", path);
    snprintf(b->says, sizeof(b->says), "backend '%s': %s", at->name, text);
    if (!try_refused(b, t))
        return (false);
    return (!kind || was || !host_is_library_loaded(path) || kept_fail(t,
        "the library of a refused backend stays open: %s", path));
}

/* A backend that repeats its settings, as it got them, in its refusal. */
static bool try_settings(backed_t *b, rules_try_t *t)
{
    bridge_backend_t *at = &b->h.backends[1];
    char text[256];

    at->library = BRIDGE_PLAIN_REFUSING_PATH;
    backed_draw_settings(b, text, sizeof(text));
    if (b->count)
        snprintf(b->says, sizeof(b->says), "backend 'plain' would not "
            "start: %s", text);
    else
        snprintf(b->says, sizeof(b->says), "backend 'plain' cannot adopt "
            "the shared memory: this backend adopts no block");
    at->settings = b->settings;
    at->setting_count = b->count;
    return (try_refused(b, t));
}

/*
** A backend that can do a part of what enum backend_capability lists. Its
** library leaves the process with its last world exactly when it can.
*/
static bool try_kept(backed_t *b, rules_try_t *t)
{
    static const char *const PATHS[3] = { BRIDGE_TESTS_ALL_PATH,
        BRIDGE_COPYLESS_PATH, BRIDGE_TESTS_PATH };
    const char *path = PATHS[rules_below(&b->r, 3)];
    const bool was = host_is_library_loaded(path);
    const uint32_t can = backed_draw_capabilities(b);
    const bool whole = !(can & BACKED_COPY) || strcmp(path,
        BRIDGE_COPYLESS_PATH);
    bool stays = was || !(can & BACKED_UNLOAD);
    bool ok = true;

    b->h.backends[1].library = path;
    b->h.cfg.backend_count = 1;
    b->h.cfg.backends = &b->h.backends[1];
    snprintf(b->says, sizeof(b->says), "backend 'plain' states BACKEND_COPY, "
        "and its library has no entry 'instance_copy'");
    b->h.w = bridge_create(&b->h.cfg, plan_hear, nullptr);
    if (!b->h.w)
        ok = whole ? kept_fail(t, "no world: %s", plan_heard.error)
            : check_said(t, "a backend with no copy", b->says);
    else if (!whole)
        ok = kept_fail(t, "a backend with no copy is taken");
    else
        ok = backed_try_modules(b, can, t);
    if (b->h.w)
        (void)bridge_destroy(b->h.w);
    return (ok && (host_is_library_loaded(path) == stays || kept_fail(t,
        "a library %s after its last world", stays ? "is gone" : "stays")));
}

/* A granule of the most is good, if the system has the memory for it. */
static bool try_most(backed_t *b, rules_try_t *t)
{
    b->h.backends[1].library = BRIDGE_TESTS_PATH;
    (void)backed_draw_capabilities(b);
    b->can[0].v.i &= ~(int64_t)BACKED_COPY;
    b->can[3].v.i = 1ll << 30;
    b->h.w = bridge_create(&b->h.cfg, plan_hear, nullptr);
    if (b->h.w)
        (void)bridge_destroy(b->h.w);
    return (b->h.w || plan_said("the operating system would not give")
        || kept_fail(t, "a granule of 1073741824 is refused: %s",
            plan_heard.error));
}

/* A granule, a reservation or a guard past its most, or an odd granule. */
static bool try_spans(backed_t *b, rules_try_t *t)
{
    static const char *const NAMES[2] = { "reservation", "guard" };
    const uint32_t k = rules_below(&b->r, 4);
    int64_t v = k < 2 ? (1ll << 62) + 1 + rules_below(&b->r, 2)
        * (int64_t)(rules_next(&b->r) >> 3) : 3ll << rules_below(&b->r, 28);

    b->h.backends[1].library = BRIDGE_TESTS_PATH;
    (void)backed_draw_capabilities(b);
    b->can[0].v.i &= ~(int64_t)BACKED_COPY;
    if (k == 3)
        v = rules_below(&b->r, 2) ? 1ll << (31 + rules_below(&b->r, 32)) : -1;
    b->can[k < 2 ? 1 + k : 3].v.i = v;
    if (k < 2)
        snprintf(b->says, sizeof(b->says), "backend 'plain' states a %s of "
            "%lld bytes, and the most is 4611686018427387904", NAMES[k],
            (long long)v);
    else
        snprintf(b->says, sizeof(b->says), "backend 'plain' states a granule "
            "of %llu, and a granule is 0, or a power of two up to "
            "1073741824", (unsigned long long)v);
    return (try_refused(b, t));
}

bool rules_backed(rules_try_t *t)
{
    static bool (*const TRIES[BACKED_KINDS])(backed_t *, rules_try_t *)
        = { try_library, try_settings, try_kept, try_spans };
    static backed_t b;
    bool ok = true;

    memset(reached, 0, sizeof(reached));
    for (uint32_t i = 0; ok && i < BACKED_TRIES; i++) {
        const uint32_t kind = i % BACKED_KINDS;

        memset(&b, 0, sizeof(b));
        b.r.state = t->seed * 0x9e3779b97f4a7c15ull + i;
        (void)rules_next(&b.r);
        b.deaf = t->flag && !strcmp(t->flag, "deaf");
        host_init(&b.h, 0, nullptr);
        plan_forget();
        ok = TRIES[kind](&b, t);
        reached[kind]++;
    }
    memset(&b, 0, sizeof(b));
    b.r.state = t->seed;
    host_init(&b.h, 0, nullptr);
    plan_forget();
    ok = ok && try_most(&b, t);
    printf("backed: seed %llu: %u libraries, %u lists of settings, %u "
        "backends, %u spans\n", (unsigned long long)t->seed, reached[0],
        reached[1], reached[2], reached[3]);
    return (ok);
}
