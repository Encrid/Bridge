/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_backed.h"

static uint32_t reached[BACKED_KINDS];

/* The libraries that the part claims to be gone, and whether each one stays. */
static const char *const GOES[BACKED_LIBRARIES] = { BRIDGE_PLAIN_OTHER_PATH,
    BRIDGE_HOLLOW_PATH, "undefined", BRIDGE_TESTS_ALL_PATH,
    BRIDGE_COPYLESS_PATH, BRIDGE_TESTS_PATH };
static bool stays[BACKED_LIBRARIES];

/* The path of the library. The module undefined has its path from host.h. */
static const char *name_library(uint32_t k)
{
    static bridge_artifact_t a;

    if (k != BACKED_MODULE)
        return (GOES[k]);
    host_name_module(&a, GOES[k]);
    return (a.bytes);
}

/*
** Opens and closes each of these libraries before the first world of the
** program. One that stays then is kept by its build, as --leaks does on macOS,
** and no claim that it goes can hold. The part says so. A library that a world
** left open is no such one, since no world ran yet.
*/
void rules_start_backed(void)
{
    for (uint32_t k = 0; k < BACKED_LIBRARIES; k++) {
        host_drop_library(host_hold_library(name_library(k)));
        stays[k] = host_is_library_loaded(name_library(k));
        if (stays[k])
            printf("backed: not claimed: this build keeps the library %s "
                "open\n", name_library(k));
    }
}

/* Whether the library is as the claim says: gone, unless its build keeps it. */
static bool is_gone(const char *path)
{
    bool kept = false;

    for (uint32_t k = 0; k < BACKED_LIBRARIES; k++)
        kept = kept || (stays[k] && !strcmp(path, name_library(k)));
    return (kept || !host_is_library_loaded(path));
}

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

/* No library, one of another ABI, one with 1 entry only, or a module. */
static const char *pick_library(backed_t *b, uint32_t kind)
{
    bridge_artifact_t a;

    host_name_module(&a, "undefined");
    backed_draw_path(b);
    return ((const char *const[4]){ b->path, BRIDGE_PLAIN_OTHER_PATH,
        BRIDGE_HOLLOW_PATH, a.bytes }[kind]);
}

/*
** Only the module can be open before: the modules of a world hold it. No other
** part opens the 2 backends that are refused.
*/
static bool try_library(backed_t *b, rules_try_t *t)
{
    bridge_backend_t *at = &b->h.backends[rules_below(&b->r, 2)];
    const uint32_t kind = rules_below(&b->r, 4);
    const char *path = pick_library(b, kind);
    const bool was = kind == 3 && host_is_library_loaded(path);
    char text[256];

    at->library = path;
    if (!kind)
        snprintf(text, sizeof(text), "cannot open backend library '%s'",
            path);
    else if (kind == 1)
        snprintf(text, sizeof(text), "backend library '%s' is of backend ABI "
            "2, and this is 1", path);
    else
        snprintf(text, sizeof(text), "backend library '%s' has no entry "
            "'%s'", path, kind == 2 ? "backend_create" : "backend_get_abi");
    snprintf(b->says, sizeof(b->says), "backend '%s': %s", at->name, text);
    if (b->holds)
        (void)host_hold_library(path);
    if (!try_refused(b, t))
        return (false);
    return (!kind || was || is_gone(path) || kept_fail(t, "the library of a refused "
        "backend stays open: %s", path));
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
** library leaves the process with its last world exactly when it can. One that
** a build keeps open was there before this world.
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
    if (b->leaves)
        (void)host_hold_library(path);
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

/*
** No system has the addresses for a reservation of 2^48 bytes or more, or for
** the largest guard. 1 seed of 8 has a granule of the most, which is good.
** The block that it would not give is a whole number of granules:
** docs/extern/bridge_backend.h.md, *memory_get_shape*.
*/
static bool try_far(backed_t *b, rules_try_t *t)
{
    static const char *const GIVES = "would not give ";
    static uint32_t most;
    const int64_t far = 1ll << (48 + rules_below(&b->r, 15));
    const bool guard = rules_below(&b->r, 4) == 0;
    const uint32_t power = 16 + rules_below(&b->r, 15);
    const uint64_t granule = 1ull << (t->seed % 8 == 1 ? 30 : power);
    const char *asked;
    char end[64];

    most += t->seed % 8 == 1;
    rules_need("a granule of the most", most);
    b->h.backends[1].library = BRIDGE_TESTS_PATH;
    (void)backed_draw_capabilities(b);
    b->can[0].v.i &= ~(int64_t)BACKED_COPY;
    b->can[1 + guard].v.i = guard ? 1ll << 62 : far;
    b->can[3].v.i = (int64_t)granule;
    b->h.cfg.backend_count = 1;
    b->h.cfg.backends = &b->h.backends[1];
    b->h.w = bridge_create(&b->h.cfg, plan_hear, nullptr);
    if (b->h.w)
        (void)bridge_destroy(b->h.w);
    snprintf(end, sizeof(end), " bytes, in a reservation of %lld bytes",
        (long long)far);
    asked = strstr(plan_heard.error, GIVES);
    if (asked && strtoull(asked + strlen(GIVES), nullptr, 10) % granule)
        return (kept_fail(t, "a block of a granule of %llu bytes: %s",
            (unsigned long long)granule, plan_heard.error));
    return ((!b->h.w && plan_said("[budget] cannot be satisfied: the "
        "operating system would not give ") && (guard || plan_said(end))) || kept_fail(t,
        "a reservation of %lld bytes says \"%s\"", (long long)far,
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
    bridge_artifact_t planned;
    void *held;
    bool ok = true;

    host_name_module(&planned, "planned");
    held = host_hold_library(planned.bytes);
    memset(reached, 0, sizeof(reached));
    for (uint32_t i = 0; ok && i < BACKED_TRIES; i++) {
        const uint32_t kind = i % BACKED_KINDS;

        memset(&b, 0, sizeof(b));
        b.r.state = t->seed * 0x9e3779b97f4a7c15ull + i;
        (void)rules_next(&b.r);
        b.deaf = t->flag && !strcmp(t->flag, "deaf");
        b.holds = t->flag && !strcmp(t->flag, "refused_open");
        b.leaves = t->flag && !strcmp(t->flag, "ended_open");
        host_init(&b.h);
        plan_forget();
        ok = TRIES[kind](&b, t);
        reached[kind]++;
    }
    memset(&b, 0, sizeof(b));
    b.r.state = t->seed;
    host_init(&b.h);
    plan_forget();
    ok = ok && try_far(&b, t);
    host_drop_library(held);
    printf("backed: seed %llu: %u libraries, %u lists of settings, %u "
        "backends, %u spans\n", (unsigned long long)t->seed, reached[0],
        reached[1], reached[2], reached[3]);
    return (ok);
}
