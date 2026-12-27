/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules_area_load.h"

/*
** The rule of a module's share of the persistent arena. A reload that states
** more persistent grows the share: in place when the bytes after it are
** free, or by a second range past a neighbour. A reload that allocates more
** than its share is refused, and the old record runs on. A grow that does
** not fit in the arena is refused. An unload gives its share back, so that
** a later load takes those bytes. A refused reload does so too: a module that
** states all the rest of the arena loads after it, and 1 byte more is refused.
** A share can have more ranges than the world has other places, and the world
** takes its own image back then too.
*/

static const char OLD[] = "game:ticker@0.1.0";
static const char NEW[] = "game:ticker@0.2.0";
static const char NAMER[] = "game:namer@0.1.0";
static const char REST[] = "game:rest@0.1.0";
static const char LAST[] = "test:last@0.1.0";

constexpr uint32_t RAL_ALLOC = 40;
constexpr uint32_t RAL_NAMER = 32;

/* 2 modules have more ranges together than a world of 64 types has places. */
constexpr uint32_t RAL_RANGES = 100;

enum { RAL_IN_PLACE, RAL_PAST, RAL_EXHAUSTED, RAL_SHRUNK, RAL_NO_FIT,
    RAL_GIVEN, RAL_PARTED, RAL_KINDS };

static const char *const KINDS[RAL_KINDS] = { "grows in place",
    "grows past a neighbour", "shares exhausted",
    "grows in place given back", "grows that do not fit",
    "shares given back", "shares in many ranges" };

typedef struct {
    uint32_t budget;
    uint32_t first;
    uint32_t next;
    bool huge;
    bool neighbour;
    uint32_t kind;
} ral_plan_t;

static int64_t get_next(const ral_plan_t *p)
{
    return (p->next + (p->huge ? 1ll << 32 : 0));
}

static uint32_t round8(uint32_t n)
{
    return ((n + 7u) & ~7u);
}

/* The kind of the reload, by the rule above. */
static uint32_t judge(const ral_plan_t *p)
{
    uint32_t had = round8(p->first);
    uint32_t extra = round8(p->next) - had;
    uint32_t free = p->budget - had - (p->neighbour ? RAL_NAMER : 0);

    if (p->huge)
        return (RAL_NO_FIT);
    if (!extra)
        return (had >= RAL_ALLOC ? RAL_IN_PLACE : RAL_EXHAUSTED);
    if (extra > free)
        return (RAL_NO_FIT);
    if (!p->neighbour)
        return (had + extra >= RAL_ALLOC ? RAL_IN_PLACE : had ? RAL_SHRUNK
            : RAL_EXHAUSTED);
    return (extra >= RAL_ALLOC ? RAL_PAST : RAL_EXHAUSTED);
}

static void state(bridge_artifact_t *a, const char *id, const char *file,
    int64_t persistent)
{
    ral_state(a, id, file);
    a->cfg.spawns = 8;
    a->cfg.persistent = persistent ? persistent : BRIDGE_NONE;
    a->cfg.reloadable = BRIDGE_TRUE;
    a->cfg.hot_reload = BRIDGE_TRUE;
}

static bool check_share(host_t *h, const char *id, uint32_t want,
    rules_try_t *t)
{
    bridge_module_usage_row_t rows[RAL_MOST] = {};
    int n = bridge_module_usage(h->w, rows, RAL_MOST);

    for (int i = 0; i < n && i < (int)RAL_MOST; i++)
        if (rows[i].identity && !strcmp(rows[i].identity, id)
            && rows[i].persistent != want)
            return (kept_fail(t, "the share of '%s' is %llu, and the rule says "
                "%u", id, (unsigned long long)rows[i].persistent, want));
    return (true);
}

/*
** The free bytes of the arena are those that no share holds. A module with no
** share loads after they are used up.
*/
static bool try_rest(host_t *h, const ral_plan_t *p, rules_try_t *t)
{
    const bool taken = p->kind == RAL_IN_PLACE || p->kind == RAL_PAST;
    const uint32_t rest = p->budget - round8(taken ? p->next : p->first)
        - (p->neighbour ? RAL_NAMER : 0);
    bridge_artifact_t a;

    state(&a, REST, "chatty", rest + 1);
    if (!bridge_load(h->w, &a))
        return (kept_fail(t, "a share of %u bytes was taken, and %u are free",
            rest + 1, rest));
    state(&a, REST, "chatty", rest);
    if (bridge_load(h->w, &a))
        return (kept_fail(t, "a share of the %u free bytes was refused: %s",
            rest, ral_last_error()));
    state(&a, LAST, "chatty", 0);
    return ((!bridge_load(h->w, &a) || kept_fail(t, "no share was refused: %s",
        ral_last_error())) && check_share(h, LAST, 0, t));
}

static bool grow(host_t *h, const ral_plan_t *p, rules_try_t *t)
{
    bool taken = p->kind == RAL_IN_PLACE || p->kind == RAL_PAST;
    const char *runs = taken ? NEW : OLD;
    bridge_artifact_t a;
    uint32_t arg[2] = {};
    uint32_t ticks;
    int rc;

    state(&a, OLD, "ticker", p->first);
    if (bridge_load(h->w, &a) || ral_frame(h->w))
        return (kept_fail(t, "the first load was refused: %s",
            ral_last_error()));
    state(&a, NAMER, "namer", RAL_NAMER);
    if (p->neighbour && bridge_load(h->w, &a))
        return (kept_fail(t, "the namer was refused: %s", ral_last_error()));
    state(&a, NEW, "ticker-alloc", get_next(p));
    rc = bridge_reload(h->w, &a, 1);
    if (rc != (taken ? 0 : 1))
        return (kept_fail(t, "the reload gave %d: %s", rc, ral_last_error()));
    if ((p->kind == RAL_EXHAUSTED || p->kind == RAL_SHRUNK)
        && !ral_count(nullptr, p->next ? "alloc: its persistent of"
        : "alloc: it stated that it keeps nothing"))
        return (kept_fail(t, "the reload was refused for another reason: %s",
            ral_last_error()));
    if (p->kind == RAL_NO_FIT && !ral_count(nullptr, "does not fit in the"))
        return (kept_fail(t, "the grow was refused for another reason: %s",
            ral_last_error()));
    ticks = ral_logs(runs, "tick", 0, nullptr);
    if (ral_frame(h->w) || ral_frame(h->w))
        return (kept_fail(t, "a frame after the reload was refused"));
    if (ral_logs(runs, "tick", UINT32_MAX, arg) != ticks + 2
        || arg[1] != (taken ? 10u : 1u))
        return (kept_fail(t, "'%s' did not tick on", runs));
    return (check_share(h, runs, round8(taken ? p->next : p->first), t)
        && try_rest(h, p, t));
}

static bool give_back(host_t *h, rules_rng_t *r, rules_try_t *t)
{
    uint32_t want = 8 * (1 + rules_below(r, 8));
    bool early = rules_below(r, 2);
    bridge_artifact_t a;

    h->cfg.budget.persistent = 64;
    if (!ral_create(h, t))
        return (false);
    state(&a, NAMER, "namer", 64);
    if (bridge_load(h->w, &a) || ral_frame(h->w))
        return (kept_fail(t, "the namer was refused: %s", ral_last_error()));
    state(&a, OLD, "ticker", want);
    if (early && !bridge_load(h->w, &a))
        return (kept_fail(t, "a share past the arena was taken"));
    if (bridge_unload(h->w, NAMER))
        return (kept_fail(t, "the unload of the namer was refused"));
    if (bridge_load(h->w, &a))
        return (kept_fail(t, "a share of %u bytes was refused after the "
            "unload: %s", want, ral_last_error()));
    if (ral_frame(h->w))
        return (kept_fail(t, "a frame after the unload was refused"));
    return (check_share(h, OLD, want, t));
}

/*
** Each of 2 modules grows past the other in turn, so each reload adds a range.
** A reload of this module adds no system and a load adds 1, so no new world
** takes the image.
*/
static bool part_share(host_t *h, rules_try_t *t)
{
    static const char *const ID[2] = { REST, LAST };
    bridge_artifact_t a;
    rules_bytes_t image;
    bool ok = true;
    int rc;

    h->cfg.budget.persistent = 2 * 8 * RAL_RANGES;
    inputs_meet(false);
    if (!ral_create(h, t))
        return (false);
    for (uint32_t i = 0; ok && i < 2 * RAL_RANGES; i++) {
        state(&a, ID[i % 2], "chatty", 8 * (1 + i / 2));
        rc = i < 2 ? bridge_load(h->w, &a) : bridge_reload(h->w, &a, 1);
        ok = !rc || kept_fail(t, "the range %u of '%s' was refused: %s", i / 2,
            ID[i % 2], ral_last_error());
    }
    ok = ok && check_share(h, REST, 8 * RAL_RANGES, t)
        && check_share(h, LAST, 8 * RAL_RANGES, t);
    if (!ok)
        return (false);
    image = rules_take(h->w, -1);
    ok = image.at && !bridge_apply_image(h->w, image.at, image.len);
    free(image.at);
    return (ok || kept_fail(t, "a world with %u ranges refuses its own image: "
        "%s", 2 * RAL_RANGES, ral_last_error()));
}

static void plan(ral_plan_t *p, rules_rng_t *r, uint32_t trial)
{
    static const uint32_t forced[5] = { RAL_IN_PLACE, RAL_PAST,
        RAL_EXHAUSTED, RAL_SHRUNK, RAL_NO_FIT };
    uint32_t tries = 0;

    do {
        p->budget = 128 + 8 * rules_below(r, 16);
        p->first = rules_below(r, 4) ? 1 + rules_below(r, 32) : 0;
        p->next = p->first + rules_below(r, rules_below(r, 2) ? 40 : 200);
        p->neighbour = rules_below(r, 2);
        p->huge = !rules_below(r, 16);
        p->kind = judge(p);
        tries++;
    } while (trial < 5 && p->kind != forced[trial] && tries < 1000);
}

bool rules_share(rules_try_t *t)
{
    rules_rng_t r = { t->seed * 0x9e3779b97f4a7c15ull ^ 0x5a4eull };
    uint32_t seen[RAL_KINDS] = {};
    ral_plan_t p;
    host_t h;
    bool ok = true;

    for (uint32_t i = 0; ok && i < 7; i++) {
        plan(&p, &r, i);
        ral_init(&h);
        h.cfg.budget.persistent = p.budget;
        ok = ral_create(&h, t) && grow(&h, &p, t);
        ral_close(&h);
        seen[p.kind]++;
        if (!ok)
            printf("share: seed %llu: trial %u: arena %u, share %u then %u, "
                "neighbour %d, kind %u\n", (unsigned long long)t->seed, i,
                p.budget, p.first, p.next, p.neighbour, p.kind);
    }
    for (uint32_t i = 0; ok && i < 2; i++) {
        ral_init(&h);
        ok = give_back(&h, &r, t);
        ral_close(&h);
        seen[RAL_GIVEN] += ok;
    }
    if (ok && t->seed == 1) {
        ral_init(&h);
        ok = part_share(&h, t);
        ral_close(&h);
        seen[RAL_PARTED] += ok;
    }
    if (ok)
        ral_reach("share", t, KINDS, seen, RAL_KINDS);
    return (ok && !t->why[0]);
}
